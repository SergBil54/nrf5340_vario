/*
 * audio_i2s.h — тонкий слой Zephyr I2S TX (nRF5340) для audio_datapath.
 *
 * Ключевое отличие от прежней версии: непрерывная передача строится на
 * блокирующем i2s_write() (timeout = K_FOREVER в конфиге). Поток-отправитель
 * вызывает audio_i2s_feed() в цикле, и драйвер сам задаёт темп — "колбэка
 * завершения TX-блока" в Zepyre нет (прежняя цепочка колбэков давала
 * рекурсию и обрыв звука после заполнения очереди).
 */
#ifndef AUDIO_I2S_H_
#define AUDIO_I2S_H_

#include <stdint.h>
#include <stdbool.h>

#include "audio_datapath.h" /* AUDIO_BLOCK_BYTES, AUDIO_SAMPLE_RATE_HZ */

/**
 * @brief Инициализация: проверка устройства, запуск Audio PLL (ACLK 12.288 МГц).
 *        Вызывается один раз (вызывается из audio_datapath_init()).
 */
void audio_i2s_init(void);

/**
 * @brief Старт потока: конфигурация I2S + постановка первого блока в очередь + TRIGGER_START.
 * @param first_block Блок AUDIO_BLOCK_BYTES с первыми сэмплами.
 * @return 0 или -errno (-EALREADY, если уже запущен).
 */
int  audio_i2s_start(const uint8_t *first_block);

/**
 * @brief Остановка: I2S_TRIGGER_DROP — оборвать после текущего блока, очередь вычистить.
 */
int  audio_i2s_stop(void);

/**
 * @brief Отдать блок в TX-очередь. БЛОКИРУЕТСЯ, пока в очереди нет места —
 *        этот вызов и есть пейсер непрерывной передачи.
 * @param block Блок AUDIO_BLOCK_BYTES.
 * @return 0 или -errno (-EIO, если поток не запущен).
 */
int  audio_i2s_feed(const uint8_t *block);

bool audio_i2s_is_started(void);

#endif /* AUDIO_I2S_H_ */