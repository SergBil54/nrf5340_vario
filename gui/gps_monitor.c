#include "gps_monitor.h"
#include "vario_state.h"
#include "app_gui.h"
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gnss.h>
#include <string.h>
#include "../src/periphery/sim33ela.h"
#include <stdio.h>
#include <math.h>

LOG_MODULE_REGISTER(gps_monitor);

void gps_monitor_key_up(void);
void gps_monitor_key_enter(void);
// void gps_monitor_key_options(void);
void gps_monitor_key_exit(void);
void gps_monitor_key_down(void);

keybord_settings_t keybord_gps_monitor = {
	.up_click_content_type =    TEXT_CONT, .up_click_content.text = "",	            .up_click_cb = NULL,
    .up_1s_click_content_type = TEXT_CONT, .up_1s_click_content.text = 	"",	        .up_1s_click_cb = NULL,
    .up_3s_click_content_type = TEXT_CONT, .up_3s_click_content.text = 	"",	        .up_3s_click_cb = NULL,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict =    &back_icon,.enter_click_cb = gps_monitor_exit,
    .enter_1s_click_content_type = TEXT_CONT, .enter_1s_click_content.text = "",	    .enter_1s_click_cb = NULL,
    .enter_3s_click_content_type = TEXT_CONT, .enter_3s_click_content.text = "",        .enter_3s_click_cb = NULL,

    .down_click_content_type =    TEXT_CONT, .down_click_content.text = "",	                .down_click_cb = NULL,
    .down_1s_click_content_type = TEXT_CONT, .down_1s_click_content.text = 	"",	            .down_1s_click_cb = NULL,
    .down_3s_click_content_type = TEXT_CONT, .down_3s_click_content.text = 	"",	            .down_3s_click_cb = NULL,
};

void gps_monitor_init(void)
{
    // global system settings
    system_state.keybord.settings = &keybord_gps_monitor;
    exec_pointer = gps_monitor_process;
    system_state.curent_screen = EXEC_SCREEN; 
}

void gps_monitor_exit(void)
{
    system_state.keybord.settings = &keybord_menu_screen;
    exec_pointer = NULL;
    system_state.curent_screen = MENU_SCREEN;
}

#define DEG_TO_RAD(angle) ((angle) * M_PI / 180.0)

typedef struct {
    int x;
    int y;
} Point2D;

Point2D get_screen_coords(double azimuth, double distance, int x_center, int y_center, double r_max) {
    Point2D pt;
    
    // 1. Переводим азимут в радианы
    double azimuth_rad = DEG_TO_RAD(azimuth);
    
    // 2. Масштабируем удаление из диапазона 0-90 в пиксели
    double distance_px = distance * (r_max / 90.0);
    
    // 3. Считаем экранные координаты (учитывая, что Y растет вниз)
    // lrint() округляет double до ближайшего long int
    pt.x = x_center + lrint(distance_px * sin(azimuth_rad));
    pt.y = y_center - lrint(distance_px * cos(azimuth_rad));
    
    return pt;
}

void gps_monitor_process(void)
{
    char tmp_str[20];

    // header
    UG_FontSelect(&FONT_16X26);
    UG_FontSetHSpace(0);
    UG_FillFrame(0,21,364,48,UG_BLACK);
    UG_SetBackcolor(UG_BLACK);
    UG_SetForecolor(UG_WHITE);
    UG_PutString(3,22,"GNSS MONITOR");

    // paint sky
    UG_DrawCircle(93,146,90,UG_BLACK);
    UG_DrawCircle(93,146,92,UG_BLACK);
    UG_DrawCircle(93,146,60,UG_BLACK);
    UG_DrawCircle(93,146,30,UG_BLACK);
    UG_DrawCircle(93,146,2,UG_BLACK);
    Point2D trgt;
    UG_SetBackcolor(UG_WHITE);
    UG_SetForecolor(UG_BLACK);
    for(uint8_t i=0; i<gnss_satellites_count; ++i){
        trgt = get_screen_coords(gnss_cur_satellites[i]. azimuth, gnss_cur_satellites[i].elevation, 93, 146, 90);
        switch (gnss_cur_satellites[i].system)
        {
        case GNSS_SYSTEM_GPS:
            UG_FillCircle(trgt.x, trgt.y, 5, UG_BLACK);
            UG_DrawCircle(trgt.x, trgt.y, 6, UG_WHITE);
            break;
        case GNSS_SYSTEM_GLONASS:
            UG_FillFrame(trgt.x-5, trgt.y-5,trgt.x+5, trgt.y+5, UG_BLACK);
            UG_DrawFrame(trgt.x-6, trgt.y-6,trgt.x+6, trgt.y+6, UG_WHITE);
            break;
        case GNSS_SYSTEM_GALILEO:
            UG_FillCircle(trgt.x, trgt.y, 5, UG_WHITE);
            UG_DrawCircle(trgt.x, trgt.y, 5, UG_BLACK);
            break;
        case GNSS_SYSTEM_QZSS:
            UG_FillFrame(trgt.x-5, trgt.y-5,trgt.x+5, trgt.y+5, UG_WHITE);
            UG_DrawFrame(trgt.x-5, trgt.y-5,trgt.x+5, trgt.y+5, UG_BLACK);
            break;
        }
        // paint list
        // uint8_t idx = 0;
        // for (;;) {
        //     if(idx>6 || idx > visible_index-1){
        //         break;
        //     }
        //     UG_PutString(3, 49 + (idx * 27), visible_items[idx].file_name);
        //     if (visible_items[idx].type == FS_DIR_ENTRY_DIR) {
        //         UG_PutString(347, 49 + (idx * 27), ">");     
        //     }
        //     ++idx;
        // }
    }
    //legend
    UG_SetBackcolor(UG_WHITE);
    UG_SetForecolor(UG_BLACK);
    UG_FontSelect(&FONT_8X12);
    UG_FillCircle(186, 55, 5, UG_BLACK);UG_DrawCircle(186, 55, 6, UG_WHITE);UG_PutString(193,50,"GPS");
    UG_FillFrame(230, 50, 240, 60, UG_BLACK);UG_DrawFrame(229, 49, 241, 61, UG_WHITE);UG_PutString(242,50,"GLONASS");

    UG_FillCircle(186, 67, 5, UG_WHITE);UG_DrawCircle(186, 67, 5, UG_BLACK);UG_PutString(193,62,"GALILEO");
    UG_FillFrame(253, 62, 264, 72, UG_WHITE);UG_DrawFrame(253, 62, 264, 72, UG_BLACK);UG_PutString(266,62,"QZSS");
    //counters
    sprintf(tmp_str,"IN VIEW %d", gnss_satellites_count);
    UG_PutString(190,73,tmp_str);
    sprintf(tmp_str,"IN USE %d", gnss_curent_data.info.satellites_cnt);
    UG_PutString(190,87,tmp_str);
    sprintf(tmp_str,"HDOP %.2f", gnss_curent_data.info.hdop/1000);
    UG_PutString(190,101,tmp_str);

    switch (gnss_curent_data.info.fix_quality){
    case GNSS_FIX_QUALITY_ESTIMATED:
        UG_PutString(190,115,"FIX:ESTIMATED");break;
    case GNSS_FIX_QUALITY_FLOAT_RTK:
        UG_PutString(190,115,"FIX:FLOAT RTK");break;
    case GNSS_FIX_QUALITY_RTK:
        UG_PutString(190,115,"FIX:RTK");break;
    case GNSS_FIX_QUALITY_GNSS_PPS:
        UG_PutString(190,115,"FIX:GNSS PPS");break;
    case GNSS_FIX_QUALITY_DGNSS:
        UG_PutString(190,115,"FIX:DGNSS");break;
    case GNSS_FIX_QUALITY_GNSS_SPS:
        UG_PutString(190,115,"FIX:GNSS SPS");break;
    case GNSS_FIX_QUALITY_INVALID:
        UG_PutString(190,115,"FIX:INVALID");break;
    }



    // draw index
    // idx = current_index - current_index_ofset;
    // UG_DrawRoundFrame(1, 47 + (idx * 27), 363, 78 + (idx * 27), 10, UG_BLACK);

}

void gps_monitor_key_up(void)
{
    // if (current_index > 0){
    //     --current_index;
    //     if(current_index-1 < current_index_ofset && current_index_ofset >0){
    //         current_index_ofset = current_index;
    //     }
    //     need_update = true;
    // }
}

void gps_monitor_key_down(void)
{
    // if (current_index < current_items_count) {
    //     ++current_index;
    //     if(current_index > current_index_ofset+6){
    //         current_index_ofset = current_index - 6;
    //     }
    //     need_update = true;
    // }
}

void gps_monitor_key_enter(void)
{
    
}