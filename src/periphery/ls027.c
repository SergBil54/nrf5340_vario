// // /* Добавляем 2 к номеру строки и фиктивному байту формата line_buf для каждой строки.
// //  * +-------------------+-------------------+----------------+
// //  * | line num (8 bits) | data (WIDTH bits) | dummy (8 bits) |
// //  * +-------------------+-------------------+----------------+
// //  */
// // 400 * 240

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <string.h>

#include "ls027.h"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(ls027);

#define LS027_BYTES_PER_LINE  ((400 / 8) + 2)
#define LS027_BUFFER_SIZE   (LS027_BYTES_PER_LINE * 240)

#define LS027_BIT_WRITECMD    0x01
#define LS027_BIT_VCOM        0x02
#define LS027_BIT_CLEAR       0x04

static uint8_t lcd_buff[LS027_BUFFER_SIZE];

/* Получаем CS пин из DTS. Убедитесь, что в devicetree есть алиас lcd_cs */
static struct gpio_dt_spec lcd_cs = GPIO_DT_SPEC_GET_OR(DT_ALIAS(lcd_cs) , gpios, {0});

/* Получаем SPI устройство из DeviceTree по лейблу spi1 */
static const struct device *spi_dev = DEVICE_DT_GET(DT_NODELABEL(spi1));

/* Конфигурация SPI для Zephyr API. Частота 8МГц, режим Mode 0, передача LSB (младшим битом вперед) */
static const struct spi_config spi_cfg = {
    .frequency = 8000000U,
    .operation = SPI_OP_MODE_MASTER | SPI_TRANSFER_LSB | SPI_WORD_SET(8),
    .slave = 0,
};

static volatile bool lcd_inited = false;

/* Драйвер будет обрабатывать переключение VCOM */
static void ls027_vcom_toggle(void *a, void *b, void *c)
{
    static struct gpio_dt_spec lcd_com = GPIO_DT_SPEC_GET_OR(DT_ALIAS(lcd_com) , gpios, {0});
    if (!device_is_ready(lcd_com.port)) {
        LOG_ERR("VCOM GPIO device not ready");
        return;
    }
    gpio_pin_configure_dt(&lcd_com, GPIO_OUTPUT_ACTIVE);
	gpio_pin_set_dt(&lcd_com, false);
	while (1) {
		gpio_pin_set_dt(&lcd_com, true);
		k_usleep(3);
		gpio_pin_set_dt(&lcd_com, false);
		k_msleep(1000 / 60);
	}
}

K_THREAD_STACK_DEFINE(vcom_toggle_stack, 256);
struct k_thread vcom_toggle_thread;

void ls027_init(void)
{
    if (!device_is_ready(lcd_cs.port)) {
        LOG_ERR("LCD CS GPIO device not ready");
        return;
    }

    if (!device_is_ready(spi_dev)) {
        LOG_ERR("SPI1 device not ready! Проверьте статус в overlay");
        return;
    }

    gpio_pin_configure_dt(&lcd_cs, GPIO_OUTPUT_ACTIVE);
    gpio_pin_set_dt(&lcd_cs, false);

    /* Запускаем поток для переключения VCOM */
    k_tid_t vcom_toggle_tid = k_thread_create(&vcom_toggle_thread, vcom_toggle_stack, 
                                              K_THREAD_STACK_SIZEOF(vcom_toggle_stack),
                                              ls027_vcom_toggle, NULL, NULL, NULL, 3, 0, K_NO_WAIT);
    k_thread_name_set(vcom_toggle_tid, "ls027_vcom");

    lcd_inited = true;
    ls027_clear();
    LOG_INF("LS027 Display Driver Inited via Zephyr API");
}

void ls027_clear(void)
{
    uint8_t cmd = LS027_BIT_CLEAR;
    gpio_pin_set_dt(&lcd_cs, true);
    if (!lcd_inited) {
        return;
    }
    struct spi_buf tx_buf = { .buf = &cmd, .len = 1 };
    struct spi_buf_set tx_bufs = { .buffers = &tx_buf, .count = 1 };

    gpio_pin_set_dt(&lcd_cs, true);
    spi_write(spi_dev, &spi_cfg, &tx_bufs);
    gpio_pin_set_dt(&lcd_cs, false);
    memset(lcd_buff, 0, LS027_BUFFER_SIZE);
    for(uint8_t i = 0; i < 240; ++i){
        lcd_buff[i * LS027_BYTES_PER_LINE] = i+1;
    }
}

void ls027_fill_test(void)
{
    for(uint8_t i = 0; i < 240; ++i){
        if(i % 2){
            for(uint8_t j = 0; j < LS027_BYTES_PER_LINE-2; ++j){
                lcd_buff[(i*LS027_BYTES_PER_LINE)+j+1] = 0x55;
            }
        }
    }
}

uint8_t* ls027_get_buffer(void)
{
    return lcd_buff;
}

void ls027_update(void)
{
    uint8_t cmd = LS027_BIT_WRITECMD;
    uint8_t dummy = 0x00; // Фиктивный байт завершения транзакции Sharp LCD

    if (!lcd_inited) {
        return;
    }

    /* Описываем 3 буфера передачи для одной непрерывной SPI транзакции */
    struct spi_buf tx_buffers[3] = {
        { .buf = &cmd,     .len = 1 },                 // 1. Команда записи
        { .buf = lcd_buff, .len = LS027_BUFFER_SIZE }, // 2. Массив кадра экрана
        { .buf = &dummy,   .len = 1 }                  // 3. Завершающий байт
    };
    
    struct spi_buf_set tx_bufs = { 
        .buffers = tx_buffers, 
        .count = 3 
    };

    gpio_pin_set_dt(&lcd_cs, true);  // Поднимаем CS в High перед началом отправки
    spi_write(spi_dev, &spi_cfg, &tx_bufs); // Zephyr отправит все 3 буфера последовательно
    gpio_pin_set_dt(&lcd_cs, false); // Опускаем CS в Low
}
