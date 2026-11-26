/*
 * audio_datapath.h — аудиотракт: вариометр + системный синтезатор + WAV-плеер.
 *
 * Непрерывность передачи обеспечивает поток-отправитель (pump): он в цикле
 * наполняет блок сэмплами и вызывает audio_i2s_feed(), который блокируется
 * до освобождения места в TX-очереди. Никаких операций с SD-картой и тяжёлой
 * математики в прерывании нет.
 */
#ifndef AUDIO_DATAPATH_H_
#define AUDIO_DATAPATH_H_

#include <stdint.h>
#include <stdbool.h>

#define AUDIO_SAMPLE_RATE_HZ  16000u
#define AUDIO_BLOCK_BYTES     512u
#define AUDIO_BLOCK_SAMPLES   (AUDIO_BLOCK_BYTES / sizeof(int16_t)) /* 256 */
#define AUDIO_VOL_LEVELS      7u
#define WAV_PATH_MAX          48u

/** @brief Инициализация: ACLK/I2S, LUT синуса, потоки wav_reader и pump. */
int  audio_datapath_init(void);

/** @brief Старт аудиопотока (I2S TRIGGER_START + первый блок). */
int  audio_datapath_start(void);

/** @brief Остановка аудиопотока (I2S TRIGGER_DROP). */
int  audio_datapath_stop(void);

/**
 * @brief Воспроизвести WAV (моно, PCM 16 бит; желательно 16 кГц).
 * @param path Путь в Zephyr FS ("/SD:/voice/start.wav")
 * @param loop true — зациклить
 * @return 0 или -errno (-EAGAIN, если очередь команд занята)
 */
int  audio_datapath_play_wav(const char *path, bool loop);

/** @brief Остановить WAV-воспроизведение. */
int  audio_datapath_stop_wav(void);

/** @brief Играет ли сейчас WAV. */
bool audio_datapath_wav_is_playing(void);

/**
 * @brief Короткий системный бип (синус с затуханием).
 * @param freq_hz 1..7800; @param volume 0..1 (клампится)
 */
void audio_datapath_synth_system_sound(uint16_t freq_hz, uint16_t duration_ms, float volume);

/** @brief Включить/выключить тон вариометра (со сглаженной огибающей). */
void audio_datapath_vario_set_active(bool active);

/** @brief Громкость вариометра 0..AUDIO_VOL_LEVELS-1 (клампится). */
void audio_datapath_vario_set_volume(uint8_t level);

/** @brief Вертикальная скорость, см/с — задаёт pitch тона. */
void audio_datapath_vario_set_climb(int16_t climb_cm_s);

#endif /* AUDIO_DATAPATH_H_ */