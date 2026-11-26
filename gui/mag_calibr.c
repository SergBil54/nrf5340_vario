// #include "mag_calib.h"
// #include "../src/vario_state.h"
// #include "app_gui.h"
// #include "../src/periphery/sensors.h"

// int64_t start_time;// = k_uptime_get();

// void calibrate_magnetometer_exit(void)
// {
//     system_state.keybord.settings = &keybord_menu_screen;
//     exec_pointer = NULL;
//     system_state.curent_screen = MENU_SCREEN;
// }

// struct sensor_value raw_mag[3];
// float min_m[3] = {1000, 1000, 1000}, max_m[3] = {-1000, -1000, -1000};
// float mag_offsets[3] = {0,0,0};

// void calibrate_magnetometer(void) {
//     // char tmp[5];

//     UG_FontSelect(&FONT_16X26);
//     UG_FontSetHSpace(0);
//     UG_SetBackcolor(UG_WHITE);
//     UG_SetForecolor(UG_BLACK);
//     UG_PutString(3,22,"Rotate the device in");
//     UG_PutString(3,42,"all directions");
//     UG_PutString(3,62,"for 20 seconds");

//     // int64_t start_time = k_uptime_get();
    
//     if((k_uptime_get() - start_time) < 20000) {
//         for (int i = 0; i < 3; i++) {
//              float val = sensor_value_to_double(&mag[i]);
//             if (val < min_m[i]) min_m[i] = val;
//             if (val > max_m[i]) max_m[i] = val;
//         }
//         // sprintf(tmp, "%lld", k_uptime_get() - start_time);
//         // UG_FillFrame(3,82,40,102,UG_WHITE);
//         // UG_PutString(3,82,tmp);
//         // k_msleep(20);
//     }else{
//         // Вычисляем Hard-Iron смещение (центр сферы)
//         for (int i = 0; i < 3; i++) {
//             mag_offsets[i] = (max_m[i] + min_m[i]) / 2.0f;
//         }
//         device_settings.mag_offsets[0] = mag_offsets[0];
//         device_settings.mag_offsets[1] = mag_offsets[1];
//         device_settings.mag_offsets[2] = mag_offsets[2];
//         calibrate_magnetometer_exit();
//     }
// }

void calibrate_magnetometer_init(void)
{
    // start_time = k_uptime_get();
    // //global system settings
    // system_state.keybord.settings = NULL;
    // exec_pointer = calibrate_magnetometer;
    // system_state.curent_screen = EXEC_SCREEN; 
}