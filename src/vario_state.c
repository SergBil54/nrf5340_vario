#include "vario_state.h"
#include "periphery/explorer.h"
#include "app_gui.h"

LOG_MODULE_REGISTER(vario_state);

//out pins
const struct gpio_dt_spec amp_en = GPIO_DT_SPEC_GET_OR(DT_ALIAS(amp_pwr) , gpios, {0});
const struct gpio_dt_spec vario_pwr = GPIO_DT_SPEC_GET_OR(DT_ALIAS(sys_pwr) , gpios, {0});

// const struct device *const dev_bmp390 = DEVICE_DT_GET_ONE(bosch_bmp390); //FIXME
// const struct device *const dev_bmi270 = DEVICE_DT_GET_ONE(bosch_bmi270);
// const struct device *const dev_bmm150 = DEVICE_DT_GET_ONE(bosch_bmm150);

//*********************************
extern void Enter_menu(void);
extern void Exit_menu(void);
extern void Pre_pwr_off(void);

extern void sound_plus(void);
extern void sound_minus(void);

extern void screen_change_forvard(void);
extern void screen_change_revers(void);

extern void set_cur_altitude_zero(void);
extern void set_gps_alt(void);

keybord_settings_t keybord_main_screen = {
	.up_click_content_type =    PICT_CONT, .up_click_content.pict = 	&sound_plus_icon,   .up_click_cb =    sound_plus,
    .up_1s_click_content_type = TEXT_CONT, .up_1s_click_content.text = 	"",	                .up_1s_click_cb = NULL,
    .up_3s_click_content_type = PICT_CONT, .up_3s_click_content.pict = 	&set_curent_zero_icon,   .up_3s_click_cb = set_cur_altitude_zero,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict =    &screen_chng_fwd_icon, .enter_click_cb = screen_change_forvard,
    .enter_1s_click_content_type = PICT_CONT, .enter_1s_click_content.pict = &menu_icon,	.enter_1s_click_cb = Enter_menu,
    .enter_3s_click_content_type = PICT_CONT, .enter_3s_click_content.pict = &power_icon,   .enter_3s_click_cb = Pre_pwr_off,

    .down_click_content_type =    PICT_CONT, .down_click_content.pict = 	&sound_minus_icon,.down_click_cb =  sound_minus,
    .down_1s_click_content_type = TEXT_CONT, .down_1s_click_content.text = 	"",	            .down_1s_click_cb = NULL,
    .down_3s_click_content_type = PICT_CONT, .down_3s_click_content.pict= 	&set_gps_alt_icon,   .down_3s_click_cb = set_gps_alt,
};

//
extern void menu_item_up(void);
extern void menu_item_enter(void);
extern void menu_item_back(void);
extern void menu_item_down(void);

keybord_settings_t keybord_menu_screen = {
	.up_click_content_type =    PICT_CONT, .up_click_content.pict = &arrow_up_icon,	.up_click_cb = menu_item_up,
    .up_1s_click_content_type = TEXT_CONT, .up_1s_click_content.text = 	"",	        .up_1s_click_cb = NULL,
    .up_3s_click_content_type = TEXT_CONT, .up_3s_click_content.text = 	"",	        .up_3s_click_cb = NULL,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict =    &enter_icon,.enter_click_cb = menu_item_enter,
    .enter_1s_click_content_type = PICT_CONT, .enter_1s_click_content.pict = &back_icon,	.enter_1s_click_cb = menu_item_back,
    .enter_3s_click_content_type = TEXT_CONT, .enter_3s_click_content.text = "",	        .enter_3s_click_cb = NULL,

    .down_click_content_type =    PICT_CONT, .down_click_content.pict = &arrow_down_icon,	.down_click_cb =menu_item_down,
    .down_1s_click_content_type = TEXT_CONT, .down_1s_click_content.text = 	"",	            .down_1s_click_cb = NULL,
    .down_3s_click_content_type = TEXT_CONT, .down_3s_click_content.text = 	"",	            .down_3s_click_cb = NULL,
};

//
extern void menu_editor_next(void);
extern void menu_editor_prew(void);
extern void menu_editor_aplay(void);
extern void menu_editor_back(void);

extern void menu_edito_inc_i(void);
extern void menu_editor_dec_i(void);
extern void menu_editor_inc_s(void);
extern void menu_editor_dec_s(void);
extern void menu_editor_mode(void);

keybord_settings_t keybord_menu_editor_mode_s = {
	.up_click_content_type =    PICT_CONT, .up_click_content.pict = &plus_icon,	.up_click_cb = menu_editor_inc_s,
    .up_1s_click_content_type = TEXT_CONT, .up_1s_click_content.text = 	"",	.up_1s_click_cb = NULL,
    .up_3s_click_content_type = TEXT_CONT, .up_3s_click_content.text = 	"",	.up_3s_click_cb = NULL,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict =    &ok_icon,	.enter_click_cb = menu_editor_aplay,
    .enter_1s_click_content_type = PICT_CONT, .enter_1s_click_content.pict = &abort_icon,	.enter_1s_click_cb = menu_editor_back,
    .enter_3s_click_content_type = PICT_CONT, .enter_3s_click_content.pict = &mode_icon,	.enter_3s_click_cb = menu_editor_mode,

    .down_click_content_type =    PICT_CONT, .down_click_content.pict = &minus_icon,	.down_click_cb =menu_editor_dec_s,
    .down_1s_click_content_type = TEXT_CONT, .down_1s_click_content.text = 	"",	.down_1s_click_cb = NULL,
    .down_3s_click_content_type = TEXT_CONT, .down_3s_click_content.text = 	"",	.down_3s_click_cb = NULL,
};

keybord_settings_t keybord_menu_editor_mode_i = {
	.up_click_content_type =    PICT_CONT, .up_click_content.pict =	&arrow_up_icon,      .up_click_cb = menu_edito_inc_i,
    .up_1s_click_content_type = PICT_CONT, .up_1s_click_content.pict = &arrow_left_icon, .up_1s_click_cb = menu_editor_next,
    .up_3s_click_content_type = TEXT_CONT, .up_3s_click_content.text = 	 "",	         .up_3s_click_cb = NULL,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict =    &ok_icon,	.enter_click_cb = menu_editor_aplay,
    .enter_1s_click_content_type = PICT_CONT, .enter_1s_click_content.pict = &abort_icon,	.enter_1s_click_cb = menu_editor_back,
    .enter_3s_click_content_type = PICT_CONT, .enter_3s_click_content.pict = &mode_icon,	.enter_3s_click_cb = menu_editor_mode,

    .down_click_content_type =    PICT_CONT, .down_click_content.pict = &arrow_down_icon,	  .down_click_cb =menu_editor_dec_i,
    .down_1s_click_content_type = PICT_CONT, .down_1s_click_content.pict = &arrow_right_icon, .down_1s_click_cb = menu_editor_prew,
    .down_3s_click_content_type = TEXT_CONT, .down_3s_click_content.text = 	"",	              .down_3s_click_cb = NULL,
};
//*********************************
enum{
    CLIMB_TONE_ON_THRESHOLD = 0,
    CLIMB_TONE_OFF_THRESHOLD,
    SINK_TONE_ON_THRESHOLD,
    SINK_TONE_OFF_THRESHOLD,
};
const vario_sound_signal_thresholds_t default_vario_sound_tresholds = {
    20, 15, -300, -300
};

const vario_sound_node_t default_vario_tones[] = {
//  cm/s    Hz    ms   %    
    {-1000, 200,  100, 100},
    {-300,  280,  100, 100},
    {-51,   300,  500, 100},
    {-50,   200,  800, 5  },
    {9,     400,  600, 10 },
    {10,    400,  600, 50 },
    {116,   550,  552, 52 },
    {267,   763,  483, 55 },
    {424,   985,  412, 58 },
    {600,   1234, 322, 62 },
    {800,   1517, 241, 66 },
    {1000,  1800, 150, 70 }
};
//*********************************
system_state_t system_state = {
    .bat_voltage = 0,
    .power_off_request = false,
    .charging = false,

    .keybord.enter_hold_counter = 0,
    .keybord.up_hold_counter = 0,
    .keybord.down_hold_counter = 0,
    .keybord.up_btn_state = 0,
    .keybord.enter_btn_state = 0,
    .keybord.down_btn_state = 0,
    .keybord.settings = &keybord_main_screen,
    .curent_screen = SIMPLE_SCREEN,

    .sound_main_volume_index = 0,
    .sound_system_volume_index = 0,
    .sound_vario_volume_index = 0,
    .sound_vario_signal_thresholds = (vario_sound_signal_thresholds_t)default_vario_sound_tresholds,
    .sound_vario_tones = default_vario_tones,

    .sea_level_prs = STANDARD_SEA_LEVEL_PRESSURE_PA,
    .curent_vario = 0,
    .vario_lpf = 0.01,

    .wind_course = 0,
    .wind_speed = 0,
};

device_settings_t device_settings={
    .qfn = 1300.12,
    .qfn_from_gps = 0,
    .mag_offsets = {0.0f, 0.0f, 0.0f},
    .declination = 11,
};


imu_output_t imu_data;
//-----------------------------------------------------
//buttons
const struct gpio_dt_spec btn_up = GPIO_DT_SPEC_GET_OR(DT_ALIAS(btn_up), gpios, {0});
const struct gpio_dt_spec btn_enter = GPIO_DT_SPEC_GET_OR(DT_ALIAS(btn_enter), gpios, {0});
const struct gpio_dt_spec btn_dwn = GPIO_DT_SPEC_GET_OR(DT_ALIAS(btn_dwn), gpios, {0});

//-----------------------------------------------------
//configure file parcer

bool Load_settings(char* file_name)
{
    struct fs_file_t file;
    char str[120];
	fs_file_t_init(&file);
    //sprintf(str, "%s/config/config.txt",disk);
    if (fs_open(&file, "/SD:/config/config.txt", FS_O_READ) != 0) {
		LOG_ERR("Failed to create file config.txt");
		return false;
	}else{
        while(explorer_file_gets(&file, str, 119)){
            printk("%s", str);
        }
		fs_close(&file);
	}
    return true;
}

bool Save_settings(char* file_name)
{

    return false;
}