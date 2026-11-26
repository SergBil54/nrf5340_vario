#include <zephyr/kernel.h>
#include <zephyr/device.h>

#include "vario_state.h"

#define LOG_LEVEL CONFIG_LOG_MAX_LEVEL
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(app);

#include "periphery/ui.h"
#include "periphery/keybord.h"
#include "periphery/sensors.h"
#include "periphery/explorer.h"
#include "periphery/sim33ela.h"

#include "nrfx_clock.h"

#include "audio_datapath.h"
#include "audio_i2s.h"

#include "sample_usbd.h" 
#include <zephyr/usb/usbd.h>
#include <zephyr/usb/class/usbd_mtp.h> // Подключаем авторский хидер
#include "ble_uart.h"
#include "ble_ui.h"

#include <zephyr/drivers/gnss.h>
#include "periphery/sensors.h"


#define GNSS_SYSTEMS_PRINTF(define, supported, enabled)                                            \
	LOG_INF("\t%20s: Supported: %3s Enabled: %3s\n",                                            \
	       STRINGIFY(define), (supported & define) ? "Yes" : "No",                             \
			 (enabled & define) ? "Yes" : "No");



#if DT_NODE_HAS_STATUS_OKAY(DT_ALIAS(gnss_reset))
const struct gpio_dt_spec gnss_res = GPIO_DT_SPEC_GET_OR(DT_ALIAS(gnss_reset) , gpios, {0});
#else
#error "Узел gnss_reset (GNSS/GPS) не активен в Devicetree или выключен CONFIG_SERIAL в prj.conf!"
#endif

/* 2. Используем авторский макрос для конфигурации MTP инстанса.
 * id: 0 (соответствует первому экземпляру mtp_0)
 * manufacturer, product, version, serial_number (строго 32 символа HEX)
 * В конце перечисляем папки через макрос USBD_MTP_STORAGE_ENTRY */
USBD_MTP_DEFINE_INSTANCE(0, 
	"Sergey Bilyk", 
	"XCVario", 
	"1.0.0", 
	"0123456789ABCDEF0123456789ABCDEF",
	USBD_MTP_STORAGE_ENTRY("/nand", false),
	USBD_MTP_STORAGE_ENTRY("/sd:", false),
);

K_THREAD_DEFINE(adc_task__id, 		300,	adc_task,		NULL, NULL, NULL, 8 , 0, 1000);
K_THREAD_DEFINE(disp_task__id, 		2048,	disp_task,		NULL, NULL, NULL, 7 , 0, 0);
K_THREAD_DEFINE(keybord_task__id, 	1500,	keybord_task,	NULL, NULL, NULL, 6 , 0, 1000);

static void app_10hz_process(void)
{
	char msg[80];
	int msg_len = sprintf(msg,"$LK8EX1,%d,99999,9999,99,%d,",
			       (int)(system_state.pressure_sensor_press),
			       (int)(system_state.bat_voltage));
	uint8_t checksum = 0;
	for (int i = 1; i < msg_len; i++) {
		checksum ^= (uint8_t)msg[i];
	}
	msg_len += sprintf(&msg[msg_len],"*%02X\r\n", checksum);
	ble_uart_send(BLE_UART_ROLE_PERIPHERAL, (const uint8_t *)msg, msg_len);
}

static void app_10hz_worker(void *arg1, void *arg2, void *arg3)
{
	int64_t next_run = k_uptime_get();

	ARG_UNUSED(arg1);
	ARG_UNUSED(arg2);
	ARG_UNUSED(arg3);

	while (true) {
		app_10hz_process();
		next_run += 100;

		int64_t now = k_uptime_get();

		if (next_run <= now) {
			next_run = now + 100;
		}

		k_sleep(K_TIMEOUT_ABS_MS(next_run));
	}
}
K_THREAD_DEFINE(app_10hz_thread_id, 1024, app_10hz_worker, NULL, NULL, NULL, 9, 0, 1000);

/* Добавьте эту функцию-коллбэк перед main() для обработки подключения кабеля */
static void usb_msg_callback(struct usbd_context *const ctx, const struct usbd_msg *msg)
{
	LOG_INF("USBD message: %s", usbd_msg_type_string(msg->type));
	if (usbd_can_detect_vbus(ctx)) {
		switch (msg->type) {
		case USBD_MSG_VBUS_READY:
			LOG_INF("USB Cable Connected! Enabling MTP...");
			usbd_enable(ctx);
			break;
		case USBD_MSG_VBUS_REMOVED:
			LOG_INF("USB Cable Disconnected! Disabling MTP...");
			usbd_disable(ctx);
			break;
		default:
			break;
		}
	}
}

static const struct ble_uart_callbacks ble_callbacks = {
    .device_found = on_device_found,
    .connection_changed = on_role_connection_changed,
    .peer_connection_changed = on_peer_connection_changed,
    .peer_data_received = NULL,//on_peer_data_received,
    .peer_send_complete = NULL,//on_send_complete,
    .role_error = NULL,//on_ble_error,
};

int main(void)
{
	LOG_INF("nRF5340 APP core started");
	int ble_err = ble_uart_init(&ble_callbacks);
	if (ble_err != 0) {
		LOG_ERR("BLE UART initialization failed: %d", ble_err);
	}else{
		ble_uart_set_roles(BLE_UART_ROLE_PERIPHERAL);
	}
	//--------------------------------------------
	explorer_mount_disk("sd");
	if(!explorer_check_filesystem("/sd:")){
		explorer_format_disc("sd:");
		explorer_recovery_fs("/sd:");
	}
	//--------------------------------------------
	int ret = audio_datapath_init();  /* ACLK/I2S, LUT, потоки wav_reader + pump */
	if (ret != 0) {
		LOG_ERR("audio_datapath_init: %d", ret);
	}else{
		ret = audio_datapath_start();     /* I2S TRIGGER_START + подпитка очереди */
		if (ret != 0) {
			LOG_ERR("audio_datapath_start: %d", ret);
		}else{
			audio_datapath_synth_system_sound(2200, 120, 1.0f);
		}
	}
	//--------------------------------------------
	struct usbd_context *usb_ctx;
	LOG_INF("Initializing USB Engine...");
	usb_ctx = sample_usbd_init_device(usb_msg_callback);
	if (usb_ctx == NULL) {
		LOG_ERR("Failed to initialize official USB sample device context");
		return -ENODEV;
	}
	LOG_INF("USB MTP Stack fully operational. Connect cable to PC.");

	//--------------------------------------------	
	// gps_Init();
	int err; 
  	err = gpio_pin_configure_dt(&gnss_res, GPIO_OUTPUT_ACTIVE);
  	if (err) {
    	LOG_ERR("GNSS RESET error");
		//return;
	}
  	gpio_pin_set_dt(&gnss_res, false);
  	k_usleep(100);
  	gpio_pin_set_dt(&gnss_res, true);

    const struct device *gnss_dev = DEVICE_DT_GET(DT_ALIAS(gnss));
    if (!device_is_ready(gnss_dev)) {
        LOG_ERR("GNSS not ready!");
        return 0;
    }
    LOG_INF("SIM33ELA inited");

	// gnss_systems_t supported, enabled;
	// uint32_t fix_interval;
	// int rc;

	// rc = gnss_get_supported_systems(DEVICE_DT_GET(DT_ALIAS(gnss)), &supported);
	// if (rc < 0) {
	// 	LOG_INF("Failed to query supported systems (%d)\n", rc);
	// 	// return rc;
	// }
	
	// rc = gnss_get_enabled_systems(DEVICE_DT_GET(DT_ALIAS(gnss)), &enabled);
	// if (rc < 0) {
	// 	LOG_INF("Failed to query enabled systems (%d)\n", rc);
	// 	// return rc;
	// }
	// LOG_INF("GNSS Systems:\n");
	// GNSS_SYSTEMS_PRINTF(GNSS_SYSTEM_GPS, supported, enabled);
	// GNSS_SYSTEMS_PRINTF(GNSS_SYSTEM_GLONASS, supported, enabled);
	// GNSS_SYSTEMS_PRINTF(GNSS_SYSTEM_GALILEO, supported, enabled);
	// GNSS_SYSTEMS_PRINTF(GNSS_SYSTEM_BEIDOU, supported, enabled);
	// GNSS_SYSTEMS_PRINTF(GNSS_SYSTEM_QZSS, supported, enabled);
	// GNSS_SYSTEMS_PRINTF(GNSS_SYSTEM_IRNSS, supported, enabled);
	// GNSS_SYSTEMS_PRINTF(GNSS_SYSTEM_SBAS, supported, enabled);
	// GNSS_SYSTEMS_PRINTF(GNSS_SYSTEM_IMES, supported, enabled);

	// rc = gnss_get_fix_rate(DEVICE_DT_GET(DT_ALIAS(gnss)), &fix_interval);
	// if (rc < 0) {
	// 	LOG_INF("Failed to query fix rate (%d)\n", rc);
	// 	// return rc;
	// }
	// LOG_INF("Fix rate = %d ms\n", fix_interval);
	// //--------------------------------------------	
	LOG_INF("Starting 10 DOF IMU Application on nRF5340...");

    /* 1. Инициализация датчиков и настройка прерываний GPIO */
    err = imu_10dof_init();
    if (err) {
        LOG_ERR("Failed to initialize 10 DOF IMU (error %d)", err);
        // return err;
    }

    LOG_INF("IMU initialized. Waiting for static calibration completion...");

    /* 2. Ждем окончания автоматической калибровки (около 2.5–3 секунд) */
    // while (1) {
    //     imu_10dof_get_data(&imu_data);
    //     if (imu_data.is_calibrated) {
    //         LOG_INF("Calibration DONE! Starting main telemetry loop.");
    //         break;
    //     }
    //     k_msleep(100);
    // }





	//--------------------------------------------	
	while (1) {
		k_sleep(K_FOREVER);
	}
	

	return 0;
}
