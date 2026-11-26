#ifndef _APP_GUI_H_
#define _APP_GUI_H_

#include "menu.h"
#include "ugui.h"

typedef struct
{
    bool pointActual;
    bool gpsActual;
    int16_t vario;
    // int16_t alt;
    double lat;
    double lng;
}thermoPoint_t;

extern void (*exec_pointer)(void);
//button icons
extern const UG_BMP power_icon;
extern const UG_BMP menu_icon;
extern const UG_BMP ok_icon;
extern const UG_BMP enter_icon;
extern const UG_BMP back_icon;
extern const UG_BMP abort_icon;
extern const UG_BMP arrow_down_icon;
extern const UG_BMP arrow_left_icon;
extern const UG_BMP arrow_right_icon;
extern const UG_BMP arrow_up_icon;
extern const UG_BMP minus_icon;
extern const UG_BMP plus_icon;
extern const UG_BMP sound_minus_icon;
extern const UG_BMP sound_plus_icon;
extern const UG_BMP mode_icon;
extern const UG_BMP set_curent_zero_icon;
extern const UG_BMP set_gps_alt_icon;
extern const UG_BMP screen_chng_rew_icon;
extern const UG_BMP screen_chng_fwd_icon;
// widgets icons
extern const UG_BMP  wdgt_height_icon;
extern const UG_BMP  wdgt_vario_icon;
extern const UG_BMP  wdgt_glide_icon;
extern const UG_BMP  wdgt_speed_icon;
extern const UG_BMP  wdgt_wind_icon;
extern const UG_BMP  wdgt_time_icon;

void appGUIinit(void);
void DrawGUI(void);
void DrawMainScreen(void);

void DrawDebugScreen(void);

//***************************
void Enter_menu(void);
void Exit_menu(void);
void Pre_pwr_off(void);

void sound_plus(void);
void sound_minus(void);

void screen_change_forvard(void);
void screen_change_revers(void);

void set_cur_altitude_zero(void);
void set_gps_alt(void);

#endif