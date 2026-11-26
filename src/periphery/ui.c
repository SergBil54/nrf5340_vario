#include "ui.h"
#include "ls027.h"

#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>

#include <zephyr/drivers/gpio.h>

#include <stdio.h>
#include <string.h>

#include "../gui/ugui.h"
#include "../gui/app_gui.h"
#include "../vario_state.h"

#include "keybord.h"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(ui);

#define LOG_LEVEL CONFIG_LOG_MAX_LEVEL

#if !DT_NODE_EXISTS(DT_PATH(zephyr_user)) || \
	!DT_NODE_HAS_PROP(DT_PATH(zephyr_user), io_channels)
#error "No suitable devicetree overlay specified"
#endif

#define DT_SPEC_AND_COMMA(node_id, prop, idx) \
	ADC_DT_SPEC_GET_BY_IDX(node_id, idx),

static const struct adc_dt_spec adc_channels[] = { DT_FOREACH_PROP_ELEM(DT_PATH(zephyr_user), io_channels, DT_SPEC_AND_COMMA)};

void init_gpio()
{
	gpio_pin_configure_dt(&vario_pwr, GPIO_OUTPUT_ACTIVE);
	gpio_pin_set_dt(&vario_pwr, true);
	gpio_pin_configure_dt(&amp_en, GPIO_OUTPUT_ACTIVE);
	gpio_pin_set_dt(&amp_en, true);
	gpio_pin_configure_dt(&btn_up, GPIO_INPUT);    
	gpio_pin_configure_dt(&btn_enter, GPIO_INPUT); 
	gpio_pin_configure_dt(&btn_dwn, GPIO_INPUT);   
}

//---------------------------------------------------
//display

void disp_task(void)
{
	LOG_DBG("Display task init");
	init_gpio();
	LOG_DBG("Display task gpio cmpl");
	ls027_init();
	LOG_DBG("Display task init cmpl");
	UG_Init(ls027_get_buffer(), 400, 240);
	ls027_update();
	appGUIinit();
	LOG_DBG("Display task started");
	while(1){
		DrawGUI();
		ls027_update();
		k_msleep(50);
	}
}

void adc_task(void)
{
	int err;
	uint16_t buf;
	struct adc_sequence sequence = {
		.buffer = &buf,
		/* buffer size in bytes, not number of samples */
		.buffer_size = sizeof(buf),
	};

	/* Configure channels individually prior to sampling. */
	for (size_t i = 0U; i < ARRAY_SIZE(adc_channels); i++) {
		adc_channel_setup_dt(&adc_channels[i]);
	}

	while(1){
		//read adc
		for (size_t i = 0U; i < ARRAY_SIZE(adc_channels); i++) {
			int32_t val_mv;
			(void)adc_sequence_init_dt(&adc_channels[i], &sequence);
			err = adc_read(adc_channels[i].dev, &sequence);
			if (err < 0) {
				continue;
			}
			val_mv = (int32_t)buf;
			err = adc_raw_to_millivolts_dt(&adc_channels[i], &val_mv);
			/* преобразование в мВ может не поддерживаться */
			if (err < 0) {
			} else {
				system_state.bat_voltage = val_mv << 1;
			}
		}
		k_msleep(1000);
	}
}