#include "audio_vario_setup.h"
#include "vario_state.h"
#include "app_gui.h"
#include <zephyr/logging/log.h>
#include <zephyr/drivers/gnss.h>
#include <string.h>
#include "../src/periphery/sim33ela.h"
#include <stdio.h>
#include <math.h>

LOG_MODULE_REGISTER(audio_vario_setup);

void audio_vario_setup_key_up(void);
void audio_vario_setup_key_down(void);
void audio_vario_setup_key_left(void);
void audio_vario_setup_key_right(void);
void audio_vario_setup_key_enter(void);

keybord_settings_t keybord_audio_vario_setup = {
	.up_click_content_type =    PICT_CONT, .up_click_content.pict = &arrow_up_icon,	.up_click_cb = audio_vario_setup_key_up,
    .up_1s_click_content_type = TEXT_CONT, .up_1s_click_content.text = 	"",	            .up_1s_click_cb = NULL,
    .up_3s_click_content_type = TEXT_CONT, .up_3s_click_content.text = 	"",	            .up_3s_click_cb = NULL,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict = &enter_icon,  .enter_click_cb = audio_vario_setup_key_enter,
    .enter_1s_click_content_type = PICT_CONT, .enter_1s_click_content.pict = &back_icon,.enter_1s_click_cb = audio_vario_setup_exit,
    .enter_3s_click_content_type = TEXT_CONT, .enter_3s_click_content.text = "",        .enter_3s_click_cb = NULL,

    .down_click_content_type =    PICT_CONT, .down_click_content.pict = &arrow_down_icon,	.down_click_cb = audio_vario_setup_key_down,
    .down_1s_click_content_type = TEXT_CONT, .down_1s_click_content.text = 	"",	            .down_1s_click_cb = NULL,
    .down_3s_click_content_type = TEXT_CONT, .down_3s_click_content.text = 	"",	            .down_3s_click_cb = NULL,
};

keybord_settings_t keybord_audio_vario_setup_editor = {
	.up_click_content_type =    PICT_CONT, .up_click_content.pict = &arrow_up_icon,	      .up_click_cb = audio_vario_setup_key_up,
    .up_1s_click_content_type = PICT_CONT, .up_1s_click_content.pict = 	&arrow_left_icon, .up_1s_click_cb = audio_vario_setup_key_left,
    .up_3s_click_content_type = TEXT_CONT, .up_3s_click_content.text = 	"",	              .up_3s_click_cb = NULL,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict = &mode_icon,   .enter_click_cb = audio_vario_setup_key_enter,
    .enter_1s_click_content_type = PICT_CONT, .enter_1s_click_content.pict = &back_icon,.enter_1s_click_cb = audio_vario_setup_exit,
    .enter_3s_click_content_type = TEXT_CONT, .enter_3s_click_content.text = "",        .enter_3s_click_cb = NULL,

    .down_click_content_type =    PICT_CONT, .down_click_content.pict = &arrow_down_icon,	   .down_click_cb = audio_vario_setup_key_down,
    .down_1s_click_content_type = PICT_CONT, .down_1s_click_content.pict = 	&arrow_right_icon, .down_1s_click_cb = audio_vario_setup_key_right,
    .down_3s_click_content_type = TEXT_CONT, .down_3s_click_content.text = 	"",	               .down_3s_click_cb = NULL,
};

keybord_settings_t keybord_audio_vario_setup_tester = {
	.up_click_content_type =    PICT_CONT, .up_click_content.pict = &arrow_left_icon,	  .up_click_cb = audio_vario_setup_key_left,
    .up_1s_click_content_type = TEXT_CONT, .up_1s_click_content.text = 	"",               .up_1s_click_cb = NULL,
    .up_3s_click_content_type = TEXT_CONT, .up_3s_click_content.text = 	"",	              .up_3s_click_cb = NULL,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict = &mode_icon,   .enter_click_cb = audio_vario_setup_key_enter,
    .enter_1s_click_content_type = PICT_CONT, .enter_1s_click_content.pict = &back_icon,.enter_1s_click_cb = audio_vario_setup_exit,
    .enter_3s_click_content_type = TEXT_CONT, .enter_3s_click_content.text = "",        .enter_3s_click_cb = NULL,

    .down_click_content_type =    PICT_CONT, .down_click_content.pict = &arrow_right_icon,	   .down_click_cb = audio_vario_setup_key_right,
    .down_1s_click_content_type = TEXT_CONT, .down_1s_click_content.text = 	"",                .down_1s_click_cb = NULL,
    .down_3s_click_content_type = TEXT_CONT, .down_3s_click_content.text = 	"",	               .down_3s_click_cb = NULL,
};

enum{
    mode_view=0,
    mode_edit,
    mode_test_sound,
}edit_mode;

enum{
    rate_param=0,
    freq_param,
    cycle_param,
    duty_param,
}editet_params;

uint8_t mode = mode_view;
uint8_t mode_selector = 0;

uint8_t editing_node = 0;
uint8_t editing_parametr = 0;

bool sound_switcer = false;
int16_t current_test_point = 0;


void audio_vario_setup_init(void)
{
    // global system settings
    system_state.keybord.settings = &keybord_audio_vario_setup;
    exec_pointer = audio_vario_setup_process;
    system_state.curent_screen = EXEC_SCREEN; 
}

void audio_vario_setup_exit(void)
{
    switch (mode){
    case mode_view:
        system_state.keybord.settings = &keybord_menu_screen;
        exec_pointer = NULL;
        system_state.curent_screen = MENU_SCREEN;
        break;
    case mode_edit:
    case mode_test_sound:
        mode = mode_view;
        system_state.keybord.settings = &keybord_audio_vario_setup;
        break;
    }
}

void audio_vario_setup_process(void)
{
    char tmp_str[20];

    // header
    UG_FontSelect(&FONT_16X26);
    UG_FontSetHSpace(0);
    UG_FillFrame(0,21,364,48,UG_BLACK);
    UG_SetBackcolor(UG_BLACK);
    UG_SetForecolor(UG_WHITE);
    UG_PutString(3,22,"VARIO SOUND EDITOR");

    //paint keybord
    UG_FontSelect(&FONT_16X26);
    //paint legend

    //paint grid of the graphs
    UG_SetBackcolor(UG_WHITE);
    UG_SetForecolor(UG_BLACK);
    UG_FontSelect(&FONT_6X10);
    // 250 * 170
    UG_DrawLine( 20, 50,  20, 220, 100, 1, UG_BLACK);
    UG_DrawLine(145, 50, 145, 220, 100, 1, UG_BLACK);
    UG_DrawLine(270, 50, 270, 220, 100, 1, UG_BLACK);
    UG_DrawLine(20, 220, 270, 220, 100, 1, UG_BLACK);
    //duty
    UG_PutString(1, 50, "100");
    UG_PutString(13,210,"0");
    //cycle, freq
    UG_PutString(271, 50, "2000");
    UG_PutString(271,210,"10");
    //paint graphs
    uint16_t x1, x2, y1, y2;
    for(uint8_t i=0; i<11; ++i){
        x1 = 0.125 * system_state.sound_vario_tones[i].rate + 145;
        x2 = 0.125 * system_state.sound_vario_tones[i+1].rate + 145;
        y1 = 220-(1.7f * system_state.sound_vario_tones[i].duty);
        y2 = 220-(1.7f * system_state.sound_vario_tones[i+1].duty);
        UG_DrawLine(x1,y1,x2,y2, 100, 1,UG_BLACK);
        y1 = 220-(0.085f * system_state.sound_vario_tones[i].cycle);
        y2 = 220-(0.085f * system_state.sound_vario_tones[i+1].cycle);
        UG_DrawLine(x1,y1,x2,y2, 100, 2,UG_BLACK);
        y1 = 220-(0.085f * system_state.sound_vario_tones[i].hertz);
        y2 = 220-(0.085f * system_state.sound_vario_tones[i+1].hertz);
        UG_DrawLine(x1,y1,x2,y2, 100, 3,UG_BLACK);
    }
    UG_FontSelect(&FONT_8X12);
    //climb tone 
    UG_PutString(280,65,"CLIMB TONE:");
    //on
    sprintf(tmp_str,"ON %.2f",system_state.sound_vario_signal_thresholds.ClimbToneOnThreshold/100.0f);
    UG_PutString(280,78,tmp_str);
    //off
    sprintf(tmp_str,"OFF %.2f",system_state.sound_vario_signal_thresholds.ClimbToneOffThreshold/100.0f);
    UG_PutString(280,91,tmp_str);
    //sink tone
    UG_PutString(280,104,"SINK TONE:");
    //on
    sprintf(tmp_str,"ON %.2f",system_state.sound_vario_signal_thresholds.SinkToneOnThreshold/100.0f);
    UG_PutString(280,117,tmp_str);
    //off
    sprintf(tmp_str,"OFF %.2f",system_state.sound_vario_signal_thresholds.SinkToneOffThreshold/100.0f);
    switch (mode)
    {
    case mode_view:
        UG_PutString(280,130,tmp_str);
        UG_FontSelect(&FONT_12X20);
        //edit
        if(mode_selector == 0){
            UG_SetBackcolor(UG_BLACK);
            UG_SetForecolor(UG_WHITE);
            UG_FillFrame(280,145,360,170, UG_BLACK);            
        }else{
            UG_SetBackcolor(UG_WHITE);
            UG_SetForecolor(UG_BLACK);
            UG_DrawFrame(280,145,360,170, UG_BLACK);
        }
        UG_PutString(296,148,"EDIT");
        //test sound
        if(mode_selector == 1){
            UG_SetBackcolor(UG_BLACK);
            UG_SetForecolor(UG_WHITE);
            UG_FillFrame(280,175,360,200, UG_BLACK);
        }else{
            UG_SetBackcolor(UG_WHITE);
            UG_SetForecolor(UG_BLACK);
            UG_DrawFrame(280,175,360,200, UG_BLACK);
        }
        UG_PutString(296,178,"TEST");
        
        break;
    case mode_edit:
        x1 = 0.125 * system_state.sound_vario_tones[editing_node].rate + 145;
        UG_DrawLine( x1, 50, x1, 222, 100, 3, UG_BLACK);
        switch (editing_parametr){
        case rate_param:
            y1 = 220;
            break;
        case freq_param:
            y1 = 220-(0.085f * system_state.sound_vario_tones[editing_node].hertz);
            break;
        case cycle_param:
            y1 = 220-(0.085f * system_state.sound_vario_tones[editing_node].cycle);
            break;
        case duty_param:
            y1 =  220-(1.7f * system_state.sound_vario_tones[editing_node].duty);
            break;        
        }
        UG_DrawCircle(x1-1, y1, 4, UG_BLACK);        
        break;
    case mode_test_sound:
        x1 = 0.125 * current_test_point + 145;
        UG_DrawLine( x1, 50,  x1, 222, 100, 3, UG_BLACK);
        break;
    }   
}

void audio_vario_setup_key_up(void)
{
    switch (mode){
    case mode_view:
        if(mode_selector > 0)
            --mode_selector;
        break;
    case mode_edit:
        switch (editing_parametr){
        case rate_param:
            if(system_state.sound_vario_tones[editing_node].rate<1000){
                system_state.sound_vario_tones[editing_node].rate = system_state.sound_vario_tones[editing_node].rate + 10;
            }
            break;
        case freq_param:
            if(system_state.sound_vario_tones[editing_node].hertz<2000){
                ++system_state.sound_vario_tones[editing_node].hertz;
            }
            break;
        case cycle_param:
            if(system_state.sound_vario_tones[editing_node].cycle<2000){
                ++system_state.sound_vario_tones[editing_node].cycle;
            }
            break;
        case duty_param:
            if(system_state.sound_vario_tones[editing_node].duty<100){
                ++system_state.sound_vario_tones[editing_node].duty;
            }
            break;        
        }
        break;
    case mode_test_sound:
        break;
    }
}

void audio_vario_setup_key_down(void)
{
    switch (mode){
    case mode_view:
        if(mode_selector < 1)
            ++mode_selector;
        break;
    case mode_edit:
        switch (editing_parametr){
        case rate_param:
            if(system_state.sound_vario_tones[editing_node].rate>-1000){
                system_state.sound_vario_tones[editing_node].rate = system_state.sound_vario_tones[editing_node].rate - 10;
            }
            break;
        case freq_param:
            if(system_state.sound_vario_tones[editing_node].hertz>200){
                --system_state.sound_vario_tones[editing_node].hertz;
            }
            break;
        case cycle_param:
            if(system_state.sound_vario_tones[editing_node].cycle>10){
                --system_state.sound_vario_tones[editing_node].cycle;
            }
            break;
        case duty_param:
            if(system_state.sound_vario_tones[editing_node].duty>0){
                --system_state.sound_vario_tones[editing_node].duty;
            }
            break;        
        }
        break;
    case mode_test_sound:
        break;
    }
}

void audio_vario_setup_key_left(void)
{
    switch (mode){
    case mode_view:
        break;
    case mode_edit:
        if(editing_node>0){
            --editing_node;
            editing_parametr = 0;
        }
        break;
    case mode_test_sound:
        if(current_test_point>-1000){
            current_test_point = current_test_point - 10;
        }
        break;
    }
}

void audio_vario_setup_key_right(void)
{
    switch (mode){
    case mode_view:
        break;
    case mode_edit:
        if(editing_node<11){
            ++editing_node;
            editing_parametr = 0;
        }
        break;
    case mode_test_sound:
        if(current_test_point<1000){
            current_test_point = current_test_point + 10;
        }
        break;
    }
}

void audio_vario_setup_key_enter(void)
{
    switch (mode){
    case mode_view:
        mode = mode_selector + 1;
        if (mode == mode_edit)
        {
            editing_parametr = 0;
            editing_node = 0;
            system_state.keybord.settings = &keybord_audio_vario_setup_editor;
        }        
        if(mode == mode_test_sound){
            current_test_point = 0;
            system_state.keybord.settings = &keybord_audio_vario_setup_tester;
        }
        break;
    case mode_edit:
        ++editing_parametr;
        if(editing_parametr>duty_param){
            editing_parametr = 0;
        }
        break;
    case mode_test_sound:
        break;
    }
}
