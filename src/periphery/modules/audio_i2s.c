/*
 * audio_i2s.c — Zephyr I2S TX для nRF5340 (i2s_tx из devicetree).
 *
 * Пул mem_slab ограничивает число блоков в очереди драйвера (4 x 16 мс =
 * 64 мс буферизации). Порядок работы:
 *   audio_i2s_init();
 *   audio_i2s_start(first);            // первый блок
 *   while (...) { audio_i2s_feed(buf); } // блокируется до появления места
 */
#include "audio_i2s.h"

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2s.h>
#include <nrfx_clock.h>

#define I2S_NODE              DT_NODELABEL(i2s_tx)
#define HFCLKAUDIO_12_288_MHZ 0x9BAE /* значение CONFIG для ACLK 12.288 МГц (nRF5340 PS) */

/* Блоков в TX-очереди одновременно. 4 x 512 Б = 2 КБ RAM. */
#define I2S_TX_QUEUE_BLOCKS 4

static const struct device *i2s_dev = DEVICE_DT_GET(I2S_NODE);
static bool i2s_started;

K_MEM_SLAB_DEFINE_STATIC(i2s_mem_slab, AUDIO_BLOCK_BYTES, I2S_TX_QUEUE_BLOCKS, 4);

static struct i2s_config i2s_cfg = {
	.word_size = 16,
	.channels = 1,
	.format = I2S_FMT_DATA_FORMAT_I2S,
	.options = I2S_OPT_BIT_CLK_CONTROLLER | I2S_OPT_FRAME_CLK_CONTROLLER,
	.frame_clk_freq = AUDIO_SAMPLE_RATE_HZ,
	.mem_slab = &i2s_mem_slab,
	.block_size = AUDIO_BLOCK_BYTES, 
	.timeout = -1,
};

bool audio_i2s_is_started(void)
{
	return i2s_started;
}

int audio_i2s_feed(const uint8_t *block)
{
	if (!i2s_started || block == NULL) {
		return -EIO;
	}

	void *slab_buf = NULL;
	int ret = k_mem_slab_alloc(&i2s_mem_slab, &slab_buf, K_FOREVER);
	if (ret != 0) {
		return ret;
	}

	memcpy(slab_buf, block, AUDIO_BLOCK_BYTES);

	ret = i2s_write(i2s_dev, slab_buf, AUDIO_BLOCK_BYTES);
	if (ret != 0) {
		k_mem_slab_free(&i2s_mem_slab, slab_buf);
		return ret;
	}
	return 0;
}

int audio_i2s_start(const uint8_t *first_block)
{
	if (i2s_started) {
		return -EALREADY;
	}
	if (first_block == NULL) {
		return -EINVAL;
	}

	int ret = i2s_configure(i2s_dev, I2S_DIR_TX, &i2s_cfg);
	if (ret != 0) {
		return ret;
	}

	i2s_started = true;

	ret = audio_i2s_feed(first_block);
	if (ret != 0) {
		i2s_started = false;
		return ret;
	}

	ret = i2s_trigger(i2s_dev, I2S_DIR_TX, I2S_TRIGGER_START);
	if (ret != 0) {
		i2s_started = false;
		return ret;
	}
	return 0;
}

int audio_i2s_stop(void)
{
	if (!i2s_started) {
		return -EALREADY;
	}

	/* DROP: доиграть текущий блок и вычистить очередь (драйвер
	 * освободит блоки mem_slab сам). */
	int ret = i2s_trigger(i2s_dev, I2S_DIR_TX, I2S_TRIGGER_DROP);
	i2s_started = false;
	return ret;
}

void audio_i2s_init(void)
{
	__ASSERT_NO_MSG(device_is_ready(i2s_dev));

	/* ACLK для I2S master: 12.288 МГц */
	nrfx_clock_hfclkaudio_config_set(HFCLKAUDIO_12_288_MHZ);
	NRF_CLOCK->EVENTS_HFCLKAUDIOSTARTED = 0; /* сбросить "залипший" флаг */
	NRF_CLOCK->TASKS_HFCLKAUDIOSTART = 1;
	while (!NRF_CLOCK->EVENTS_HFCLKAUDIOSTARTED) {
		k_msleep(1);
	}
}