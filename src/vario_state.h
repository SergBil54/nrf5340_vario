#ifndef _VARIO_STATE_H_
#define _VARIO_STATE_H_

#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include "periphery/keybord.h"
#include "../gui/ugui.h"
#include "periphery/sensors.h"

typedef struct{
    int16_t rate;   // -1000 - 1000 cm/s
    uint16_t hertz; // 200 - 2000 Hz
    uint16_t cycle; // ms
    uint8_t duty;   // 0 - 100 %
}vario_sound_node_t; // 12 nodes

typedef struct 
{
    int16_t ClimbToneOnThreshold; 
    int16_t ClimbToneOffThreshold;
    int16_t SinkToneOnThreshold;
    int16_t SinkToneOffThreshold;    
}vario_sound_signal_thresholds_t;


enum {
    TEXT_CONT = 0,
    PICT_CONT,
};

typedef struct {
    uint8_t up_btn_state;
    uint8_t enter_btn_state;
    uint8_t down_btn_state;

    uint8_t enter_hold_counter;    
    uint8_t up_hold_counter;
    uint8_t down_hold_counter;

    keybord_settings_t *settings;
}keybord_state_t;

#define M_PI		3.14159265358979323846
#define DEG_TO_RAD(angle) ((angle) * M_PI / 180.0)

#define STANDARD_SEA_LEVEL_PRESSURE_PA  101325   ///< Standard sea level pressure, unit: pa

//power state
typedef struct {
//---------------------------
// battary state
    uint32_t bat_voltage;
    bool power_off_request;
    bool charging;
//---------------------------
// GPS connection
//---------------------------
// BLE connection
//---------------------------
// keybord util
    keybord_state_t keybord;
    uint8_t curent_screen;
    uint8_t main_screen_back;
//---------------------------
// main sound
    uint8_t sound_main_volume_index;
//---------------------------
// system sound
    uint8_t sound_system_volume_index;
//---------------------------
// sound vario
    uint8_t sound_vario_volume_index;
    vario_sound_signal_thresholds_t sound_vario_signal_thresholds;
    vario_sound_node_t* sound_vario_tones;
//---------------------------
// alti
    uint32_t pressure_sensor_ambient_temp;
    double pressure_sensor_press;
    // float calibrated_altitude;

    uint32_t sea_level_prs;
    int16_t curent_alti;

//---------------------------
// vario
    float prew_altitude;
    float real_altitude;
    float curent_vario;    
    float vario_lpf;
//---------------------------
// IMU
    float roll;
    float pitch;
    float yaw;
//---------------------------
// wind
    uint16_t wind_course;
    float wind_speed;

    float baro_dt;

}system_state_t;
//out pins
extern const struct gpio_dt_spec amp_en;
extern const struct gpio_dt_spec vario_pwr;
extern const struct gpio_dt_spec gnss_res;

extern system_state_t system_state;

typedef struct {

//device settings    
    float qfn;
    int qfn_from_gps;
    float mag_offsets[3]; // Сюда запишем результат калибровки
    float  declination;
}device_settings_t;
extern device_settings_t device_settings;

extern imu_output_t imu_data;
// extern const struct device *const dev_bmp390;// = DEVICE_DT_GET_ONE(bosch_bmp390);
// extern const struct device *const dev_bmi270;// = DEVICE_DT_GET_ONE(bosch_bmi270);
// extern const struct device *const dev_bmm150;// = DEVICE_DT_GET_ONE(bosch_bmm150);

enum {
  SIMPLE_SCREEN = 0,
  STANDART_SCREEN,
  THERMAL_SCREEN,
  MENU_SCREEN,
  EXEC_SCREEN,
};

enum{
    EVNT_UP_BTN_PRESSED = 1,
    EVNT_UP_BTN_CLICK,
    EVNT_UP_BTN_HOLD_CLICK,
    EVNT_UP_BTN_HOLD_1S,
    EVNT_UP_BTN_RELEASE,

    EVNT_DOWN_BTN_PRESSED,
    EVNT_DOWN_BTN_CLICK,
    EVNT_DOWN_BTN_HOLD_CLICK,
    EVNT_DOWN_BTN_HOLD_1S,
    EVNT_DOWN_BTN_RELEASE,

    EVNT_ENTER_BTN_PRESSED,
    EVNT_ENTER_BTN_CLICK,
    EVNT_ENTER_BTN_HOLD_CLICK,
    EVNT_ENTER_BTN_HOLD_1S,
    EVNT_ENTER_BTN_RELEASE,      
};
//buttons
extern const struct gpio_dt_spec btn_up;
extern const struct gpio_dt_spec btn_enter;
extern const struct gpio_dt_spec btn_dwn;

extern keybord_settings_t keybord_main_screen;
extern keybord_settings_t keybord_menu_screen;
extern keybord_settings_t keybord_menu_editor_mode_s;
extern keybord_settings_t keybord_menu_editor_mode_i;

//
//configere file
bool Load_settings(char* file_name);
bool Save_settings(char* file_name);
#endif
