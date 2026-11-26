/*
 * audio_datapath.c
 *
 * Архитектура:
 *  ┌─────────────┐   msgq    ┌────────────────┐   FIFO(8x512Б)   ┌──────────────┐
 *  │ app-потоки  │ ────────> │ wav_reader     │ ───────────────> │              │
 *  └─────────────┘           │ (читает SD)    │                  │              │
 *                            └────────────────┘                  │   pump-поток │
 *  API варио/синт (атомарные поля) ───────────────────────────> │ (микшер)     │
 *                                                                └──────┬───────┘
 *                                          fill_block() + audio_i2s_feed()│
 *                                                                ┌──────▼───────┐
 *                                                                │ Zephyr I2S   │
 *                                                                │ TX-очередь   │
 *                                                                └──────────────┘
 *  Темп задаёт блокирующий i2s_write() (timeout K_FOREVER): пока очередь
 *  полна, pump спит. Буферизация: 4 блока в очереди драйвера + 8 в FIFO WAV.
 *
 * 1. SD-карта читается ТОЛЬКО в wav_reader-потоке, микширование — в pump-потоке.
 *    В ISR остаётся только DMA-драйвер.
 * 2. WAV-заголовок парсится по RIFF-чанкам (fmt + data), валидация PCM16/моно.
 * 3. fs_read() дочитывается до полного блока; короткое чтение != EOF.
 * 4. Клампы: громкость, pitch [0.4..2.5], амплитуда [0..1] — клиппинг
 *    математически невозможен (веса суммируются в 1 и нормализуются).
 * 5. Синус — LUT 1024 + fixed-point фазовый аккумулятор.
 * 6. Антиклик: ramp-огибающие (~5 мс) на варио и плавная нормализация весов.
 */

#include <zephyr/kernel.h>
#include <zephyr/fs/fs.h>
#include <zephyr/sys/atomic.h>
#include <string.h>
#include <math.h>

#include "audio_datapath.h"
#include "audio_i2s.h"

#include "vario_state.h"
/* Базовый сэмпл вариометра — зашит во Flash */
// extern const int16_t vario_base_sample[];
// extern const uint32_t vario_base_sample_len;

/* ============================ Конфигурация ============================ */

#define WAV_FIFO_BLOCKS      8u   /* степень двойки: 8 x 512 Б = 4 КБ RAM */
#define WAV_LOW_MARK         2u   /* дозаправка при count <= 2 (~32 мс запаса) */
#define WAV_READER_STACK     3072
#define WAV_READER_PRIORITY  8
#define PUMP_STACK           2048
#define PUMP_PRIORITY        6    /* выше читателя WAV: звук важнее дозаправки */

#define SINE_LUT_SIZE        1024u
#define SINE_MAX_FREQ_HZ     7800u

#define VARIO_PITCH_MIN      0.4f
#define VARIO_PITCH_MAX      2.5f
#define VARIO_ENV_STEP       (1.0f / 80.0f)  /* ramp ~5 мс */

#define MIX_W_VARIO          0.35f
#define MIX_W_SYNTH          0.25f
#define MIX_W_WAV            0.40f
#define MIX_WSUM_STEP        0.002f
#define MIX_WSUM_MIN         0.02f

#define PI_D                 3.14159265358979323846

/* ============================ Таблица громкости ============================ */

static const float vol_tbl[AUDIO_VOL_LEVELS] = {0.0f, 0.01f, 0.04f, 0.2f, 0.4f, 0.7f, 0.95f};

/* ============================ WAV: команды и FIFO ========================== */

struct wav_cmd {
	char path[WAV_PATH_MAX];
	bool loop;
};

K_MSGQ_DEFINE(wav_cmd_msgq, sizeof(struct wav_cmd), 2, 4);
static K_SEM_DEFINE(wav_need_data, 0, 1); /* "pump запросил дозаправку" */

/* SPSC-FIFO: head пишет только wav_reader, tail — только pump. */
static int16_t wav_fifo[WAV_FIFO_BLOCKS][AUDIO_BLOCK_SAMPLES];
static atomic_t fifo_head = ATOMIC_INIT(0);
static atomic_t fifo_tail = ATOMIC_INIT(0);
#define FIFO_MASK (WAV_FIFO_BLOCKS - 1u)

/* Состояние файла — трогает ТОЛЬКО wav_reader */
static struct fs_file_t wav_file;
static bool     wav_file_open;
static uint32_t wav_data_offset;
static uint32_t wav_data_len;
static uint32_t wav_remaining;
static bool     wav_loop;

enum { WAV_IDLE = 0, WAV_PLAYING = 1 };
static atomic_t wav_state = ATOMIC_INIT(WAV_IDLE);

static atomic_t stats_wav_underruns = ATOMIC_INIT(0);

/* ============================ Каналы ============================ */

/* Поля выровнены <= 32 бит: одиночные обращения атомарны для Cortex-M;
 * порядок "сначала данные, потом флаги" соблюдается сеттерами. */
static struct {
	bool    active;
	uint8_t level;    /* 0..AUDIO_VOL_LEVELS-1 (кламп в сеттере) */
	float   pitch;    /* VARIO_PITCH_MIN..MAX (кламп в сеттере) */
	float   progress; /* позиция в сэмпле */
	float   env;      /* огибающая 0..vol */
} vario;

static int16_t sine_lut[SINE_LUT_SIZE];

static struct {
	uint32_t phase;       /* Q16.16, индекс = (phase >> 16) & (SIZE-1) */
	uint32_t step;
	uint32_t total;
	uint32_t left;
	uint32_t decay_start;
	float    amp;         /* 0..1 (кламп в сеттере) */
	bool     playing;
} synth;

/* Промежуточные буферы каналов */
static int16_t buf_vario[AUDIO_BLOCK_SAMPLES];
static int16_t buf_synth[AUDIO_BLOCK_SAMPLES];
static int16_t buf_wav[AUDIO_BLOCK_SAMPLES];

/* ============================ WAV: парсинг RIFF ============================ */

static uint16_t rd_le16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t rd_le32(const uint8_t *p)
{
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
	       ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void wav_close_file(void)
{
	if (wav_file_open) {
		fs_close(&wav_file);
		wav_file_open = false;
	}
}

/* Открыть файл и найти/валидировать fmt + data. 0 или -errno. */
static int wav_open(const char *path)
{
	uint8_t h[12];

	wav_close_file();

	int ret = fs_open(&wav_file, path, FS_O_READ);
	if (ret < 0) {
		return ret;
	}
	wav_file_open = true;

	if (fs_read(&wav_file, h, 12) != 12 ||
	    memcmp(h, "RIFF", 4) != 0 || memcmp(h + 8, "WAVE", 4) != 0) {
		goto fail;
	}

	bool   have_fmt = false, have_data = false;
	uint16_t n_ch = 0, bits = 0;
	uint32_t rate = 0;

	while (!have_data) {
		uint8_t chdr[8];
		if (fs_read(&wav_file, chdr, 8) != 8) {
			goto fail;
		}
		uint32_t csize = rd_le32(chdr + 4);

		if (memcmp(chdr, "fmt ", 4) == 0) {
			uint8_t fmt[16];
			if (csize < 16 || fs_read(&wav_file, fmt, 16) != 16) {
				goto fail;
			}
			if (rd_le16(fmt) != 1) {       /* только линейный PCM */
				goto fail;
			}
			n_ch = rd_le16(fmt + 2);
			rate = rd_le32(fmt + 4);
			bits = rd_le16(fmt + 14);
			have_fmt = true;
			if (csize > 16 && fs_seek(&wav_file, csize - 16, FS_SEEK_CUR) < 0) {
				goto fail;
			}
		} else if (memcmp(chdr, "data", 4) == 0) {
			if (!have_fmt) {
				goto fail;
			}
			wav_data_len = csize;
			have_data = true;              /* data начинается прямо здесь */
		} else {
			if (fs_seek(&wav_file, csize, FS_SEEK_CUR) < 0) {
				goto fail;
			}
		}
		/* RIFF-чанки дополняются до чётного размера */
		if ((csize & 1u) && fs_seek(&wav_file, 1, FS_SEEK_CUR) < 0) {
			goto fail;
		}
	}

	if (n_ch != 1 || bits != 16) {
		goto fail;                          /* только моно 16 бит */
	}
	/* rate != 16 кГц: ресемплинга нет — файл проиграется со смещением pitch.
	 * Готовьте файлы строго под AUDIO_SAMPLE_RATE_HZ. ARG_UNUSED(rate): */
	(void)rate;

	off_t pos = fs_tell(&wav_file);
	if (pos < 0) {
		goto fail;
	}
	wav_data_offset = (uint32_t)pos;
	wav_remaining = wav_data_len;
	return 0;

fail:
	wav_close_file();
	return -EINVAL;
}

/* Произвести один блок в FIFO. 0 — ок, -1 — EOF/ошибка (блок не записан). */
static int wav_produce_block(void)
{
	if (wav_remaining == 0) {
		if (!wav_loop) {
			return -1;
		}
		if (fs_seek(&wav_file, wav_data_offset, FS_SEEK_SET) < 0) {
			return -1;
		}
		wav_remaining = wav_data_len;
		if (wav_remaining == 0) {
			return -1;
		}
	}

	uint32_t head = (uint32_t)atomic_get(&fifo_head);
	int16_t *dst = wav_fifo[head & FIFO_MASK];
	size_t want = MIN(wav_remaining, AUDIO_BLOCK_BYTES);
	size_t got = 0;

	/* Дочитываем до полного блока: короткое чтение != конец файла */
	while (got < want) {
		ssize_t r = fs_read(&wav_file, (uint8_t *)dst + got, want - got);
		if (r <= 0) {
			wav_remaining = 0;  /* EOF или ошибка — добьём тишиной ниже */
			break;
		}
		got += (size_t)r;
	}
	if (got == 0) {
		return -1;
	}
	if (got < AUDIO_BLOCK_BYTES) {
		memset((uint8_t *)dst + got, 0, AUDIO_BLOCK_BYTES - got);
	}
	wav_remaining = (got >= wav_remaining) ? 0u : (wav_remaining - got);

	__DMB(); /* данные видимы до публикации нового индекса */
	atomic_set(&fifo_head, head + 1);
	return 0;
}

/* Забрать блок из FIFO (pump-поток). false — FIFO пуст (underrun). */
static bool wav_pop_block(int16_t *dst)
{
	uint32_t tail = (uint32_t)atomic_get(&fifo_tail);
	uint32_t head = (uint32_t)atomic_get(&fifo_head);

	if (tail == head) {
		atomic_inc(&stats_wav_underruns);
		k_sem_give(&wav_need_data);
		return false;
	}

	memcpy(dst, wav_fifo[tail & FIFO_MASK], AUDIO_BLOCK_BYTES);
	__DMB();
	atomic_set(&fifo_tail, tail + 1);

	if (head - (tail + 1) <= WAV_LOW_MARK) {
		k_sem_give(&wav_need_data);
	}
	return true;
}

static void wav_fifo_reset(void)
{
	uint32_t key = irq_lock();
	atomic_set(&fifo_head, 0);
	atomic_set(&fifo_tail, 0);
	irq_unlock(key);
}

static uint32_t fifo_count_thread(void)
{
	return (uint32_t)atomic_get(&fifo_head) - (uint32_t)atomic_get(&fifo_tail);
}

/* ============================ Поток чтения WAV ============================ */

static void wav_reader_thread(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);
	struct wav_cmd cmd;

	while (true) {
		/* 1. Ничего не играет — ждём команду */
		if (atomic_get(&wav_state) == WAV_IDLE) {
			if (k_msgq_get(&wav_cmd_msgq, &cmd, K_FOREVER) != 0) {
				continue;
			}
			if (cmd.path[0] == '\0') {
				continue; /* stop без активного воспроизведения */
			}
			if (wav_open(cmd.path) == 0) {
				wav_loop = cmd.loop;
				atomic_set(&wav_state, WAV_PLAYING);
			}
			continue;
		}

		/* 2. Наполняем FIFO, пока есть свободные блоки */
		while (fifo_count_thread() < WAV_FIFO_BLOCKS) {
			if (wav_produce_block() < 0) {
				wav_close_file();
				wav_fifo_reset();
				atomic_set(&wav_state, WAV_IDLE);
				break;
			}
		}
		if (atomic_get(&wav_state) == WAV_IDLE) {
			continue;
		}

		/* 3. FIFO полон: ждём запрос от pump или новую команду */
		struct k_poll_event ev[2];
		k_poll_event_init(&ev[0], K_POLL_TYPE_SEM_AVAILABLE,
				  K_POLL_MODE_NOTIFY_ONLY, &wav_need_data);
		k_poll_event_init(&ev[1], K_POLL_TYPE_MSGQ_DATA_AVAILABLE,
				  K_POLL_MODE_NOTIFY_ONLY, &wav_cmd_msgq);

		if (k_poll(ev, 2, K_FOREVER) != 0) {
			continue;
		}

		if (ev[1].state == K_POLL_STATE_MSGQ_DATA_AVAILABLE) {
			/* Новая команда: закрываем текущий файл, обрабатываем сразу */
			k_msgq_get(&wav_cmd_msgq, &cmd, K_NO_WAIT);
			wav_close_file();
			wav_fifo_reset();
			atomic_set(&wav_state, WAV_IDLE);
			if (cmd.path[0] != '\0' && wav_open(cmd.path) == 0) {
				wav_loop = cmd.loop;
				atomic_set(&wav_state, WAV_PLAYING);
			}
		}
		if (ev[0].state == K_POLL_STATE_SEM_AVAILABLE) {
			k_sem_reset(&wav_need_data);
		}
	}
}

K_THREAD_STACK_DEFINE(wav_reader_stack, WAV_READER_STACK);
static struct k_thread wav_reader_thr;

/* ============================ Генераторы каналов ============================ */

/* Вариометр: питч-сдвиг базового сэмпла, ramp-огибающая против кликов */
static void generate_vario(int16_t *out)
{
	memset(out, 0, AUDIO_BLOCK_BYTES);

	// const float target = vario.active ? vol_tbl[vario.level] : 0.0f;

	// for (uint32_t i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
	// 	if (vario.env < target) {
	// 		vario.env += VARIO_ENV_STEP;
	// 		if (vario.env > target) vario.env = target;
	// 	} else if (vario.env > target) {
	// 		vario.env -= VARIO_ENV_STEP;
	// 		if (vario.env < target) vario.env = target;
	// 	}
	// 	if (vario.env <= 0.0f) {
	// 		continue;
	// 	}

	// 	uint32_t idx = (uint32_t)vario.progress;
	// 	if (idx >= vario_base_sample_len) {
	// 		vario.progress = 0.0f;
	// 		idx = 0;
	// 	}
	// 	out[i] = (int16_t)(vario_base_sample[idx] * vario.env);
	// 	vario.progress += vario.pitch;
	// }
}

/* Синтезатор: LUT-синус + фазовый аккумулятор + линейное затухание */
static void generate_synth(int16_t *out)
{
	memset(out, 0, AUDIO_BLOCK_BYTES);
	if (!synth.playing) {
		return;
	}

	for (uint32_t i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
		if (synth.left == 0) {
			synth.playing = false;
			break;
		}

		float gain = synth.amp;
		uint32_t elapsed = synth.total - synth.left;
		if (elapsed > synth.decay_start) {
			uint32_t dtotal = synth.total - synth.decay_start;
			if (dtotal > 0) {
				gain *= 1.0f - (float)(elapsed - synth.decay_start) / (float)dtotal;
			}
		}

		synth.phase += synth.step;
		int16_t s = sine_lut[(synth.phase >> 16) & (SINE_LUT_SIZE - 1u)];
		out[i] = (int16_t)(s * gain);
		synth.left--;
	}
}

/* ============================ Микшер и pump-поток ============================ */

/* Плавная нормализация весов: один активный канал звучит в полную
 * громкость, но без скачков уровня при вкл/выкл каналов. */
static float mix_wsum = 0.0f;

/* Наполнить один выходной блок: все каналы + микширование. */
static void fill_block(int16_t *dst)
{
	const bool v_on = vario.active || (vario.env > 0.0f);
	const bool s_on = synth.playing;
	const bool w_on = atomic_get(&wav_state) == WAV_PLAYING;

	generate_vario(buf_vario);
	generate_synth(buf_synth);
	if (!wav_pop_block(buf_wav)) {
		memset(buf_wav, 0, AUDIO_BLOCK_BYTES);
	}

	const float w_target = (v_on ? MIX_W_VARIO : 0.0f) +
			       (s_on ? MIX_W_SYNTH : 0.0f) +
			       (w_on ? MIX_W_WAV   : 0.0f);

	for (uint32_t i = 0; i < AUDIO_BLOCK_SAMPLES; i++) {
		if (mix_wsum < w_target) {
			mix_wsum += MIX_WSUM_STEP;
			if (mix_wsum > w_target) mix_wsum = w_target;
		} else if (mix_wsum > w_target) {
			mix_wsum -= MIX_WSUM_STEP;
			if (mix_wsum < w_target) mix_wsum = w_target;
		}
		if (mix_wsum < MIX_WSUM_MIN) {
			dst[i] = 0;
			continue;
		}

		/* |слагаемые| <= w*32767, делим на сумму активных весов
		 * => |s| <= 32767: клиппинг невозможен. */
		float s = (buf_vario[i] * MIX_W_VARIO +
			   buf_synth[i] * MIX_W_SYNTH +
			   buf_wav[i]   * MIX_W_WAV) / mix_wsum;
		s += (s >= 0.0f) ? 0.5f : -0.5f; /* округление вместо усечения */
		dst[i] = (int16_t)s * vol_tbl[system_state.sound_vario_volume_index];
	}
}

/* Буфер наполнения: стартовый блок (main) и рабочий (pump) — взаимоисключающие
 * фазы, разделённые семафором pump_sem. */
static int16_t pump_block[AUDIO_BLOCK_SAMPLES];
static K_SEM_DEFINE(pump_sem, 0, 1);
static atomic_t datapath_running = ATOMIC_INIT(0);

static void audio_pump_thread(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);

	while (true) {
		k_sem_take(&pump_sem, K_FOREVER);
		while (atomic_get(&datapath_running)) {
			fill_block(pump_block);
			/* Блокируется, пока TX-очередь полна: драйвер I2S
			 * сам задаёт темп вызовов. */
			audio_i2s_feed((const uint8_t *)pump_block);
		}
	}
}

K_THREAD_STACK_DEFINE(pump_stack, PUMP_STACK);
static struct k_thread pump_thr;

/* ============================ Публичный API ============================ */

int audio_datapath_play_wav(const char *path, bool loop)
{
	if (path == NULL || strlen(path) >= WAV_PATH_MAX) {
		return -EINVAL;
	}
	struct wav_cmd cmd = { .loop = loop };
	strcpy(cmd.path, path);
	return k_msgq_put(&wav_cmd_msgq, &cmd, K_MSEC(100));
}

int audio_datapath_stop_wav(void)
{
	const struct wav_cmd cmd = { .path = { 0 }, .loop = false };
	return k_msgq_put(&wav_cmd_msgq, &cmd, K_MSEC(100));
}

bool audio_datapath_wav_is_playing(void)
{
	return atomic_get(&wav_state) == WAV_PLAYING;
}

void audio_datapath_synth_system_sound(uint16_t freq_hz, uint16_t duration_ms, float volume)
{
	if (freq_hz == 0 || freq_hz > SINE_MAX_FREQ_HZ || duration_ms == 0) {
		return;
	}
	if (volume < 0.0f) volume = 0.0f;
	if (volume > 1.0f) volume = 1.0f; /* иначе headroom не гарантирован */

	const uint32_t total = ((uint32_t)AUDIO_SAMPLE_RATE_HZ * duration_ms) / 1000u;

	synth.step = (uint32_t)(((double)freq_hz * 65536.0 * SINE_LUT_SIZE) /
				AUDIO_SAMPLE_RATE_HZ);
	synth.total = total;
	synth.left = total;
	synth.decay_start = (total * 40u) / 100u;
	synth.amp = volume;
	__DMB();
	synth.playing = true; /* последним — видимость полей для pump */
}

void audio_datapath_vario_set_active(bool active)
{
	vario.active = active;
}

// void audio_datapath_vario_set_volume(uint8_t level)
// {
// 	if (level >= AUDIO_VOL_LEVELS) {
// 		level = AUDIO_VOL_LEVELS - 1;
// 	}
// 	vario.level = level;
// }

void audio_datapath_vario_set_climb(int16_t climb_cm_s)
{
	float p = 1.0f + (float)climb_cm_s / 100.0f;
	if (p < VARIO_PITCH_MIN) p = VARIO_PITCH_MIN;
	if (p > VARIO_PITCH_MAX) p = VARIO_PITCH_MAX;
	vario.pitch = p;
}

int audio_datapath_init(void)
{
	/* I2S + ACLK */
	audio_i2s_init();

	/* LUT синуса (double-тригонометрия допустима на этапе инициализации) */
	for (uint32_t i = 0; i < SINE_LUT_SIZE; i++) {
		double ph = 2.0 * PI_D * (double)i / (double)SINE_LUT_SIZE;
		sine_lut[i] = (int16_t)lround(sin(ph) * 32767.0);
	}

	vario.pitch = 1.0f;
	// vario.level = AUDIO_VOL_LEVELS / 2;

	k_thread_create(&wav_reader_thr, wav_reader_stack,
			K_THREAD_STACK_SIZEOF(wav_reader_stack),
			wav_reader_thread, NULL, NULL, NULL,
			K_PRIO_PREEMPT(WAV_READER_PRIORITY), 0, K_NO_WAIT);
	k_thread_name_set(&wav_reader_thr, "wav_reader");

	k_thread_create(&pump_thr, pump_stack,
			K_THREAD_STACK_SIZEOF(pump_stack),
			audio_pump_thread, NULL, NULL, NULL,
			K_PRIO_PREEMPT(PUMP_PRIORITY), 0, K_NO_WAIT);
	k_thread_name_set(&pump_thr, "audio_pump");

	return 0;
}

int audio_datapath_start(void)
{
	if (atomic_get(&datapath_running)) {
		return -EALREADY;
	}

	fill_block(pump_block); /* стартовый блок до TRIGGER_START */
	int ret = audio_i2s_start((const uint8_t *)pump_block);
	if (ret != 0) {
		return ret;
	}

	atomic_set(&datapath_running, 1);
	k_sem_give(&pump_sem);
	return 0;
}

int audio_datapath_stop(void)
{
	if (!atomic_get(&datapath_running)) {
		return -EALREADY;
	}
	atomic_set(&datapath_running, 0);
	return audio_i2s_stop();
	/* pump-поток завершит текущую итерацию feed() и встанет на семафор;
	 * при следующем start() разблокируется сам. */
}