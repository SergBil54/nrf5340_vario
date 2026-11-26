#include <stdint.h>
#include "menu.h"
#include "ugui.h"
#include "../src/vario_state.h"
#include "file_explorer.h"
#include "gps_monitor.h"
#include "audio_vario_setup.h"
#include "mag_calib.h"
#include "audio_datapath.h"

#define NULL_ENTRY Null_menu
menu_Item_t Null_menu = {(void*)0, (void*)0, (void*)0, (void*)0, MENU_FOLDER, {0x00}};
//parametrs
MAKE_FLOAT_PARAMETR(QFN, device_settings.qfn, 1400.0, 500.0, 1300, 0.1);
menu_from_list_parametr_t QFN_FROM_GPS = {(void*)&device_settings.qfn_from_gps, 1, {"Off","On","Auto","\0"}};


// test variables
bool bool_true = true;
bool bool_false = false;
int int_test = 837;
float float_test = 50.91;

MAKE_BOOL_PARAMETR(test_bool_true, bool_true, true);
MAKE_BOOL_PARAMETR(test_bool_false, bool_false, false);
MAKE_INT_PARAMETR(int_ts, int_test, 1000, -1000, 10, 1);
MAKE_FLOAT_PARAMETR(float_ts, system_state.vario_lpf, 1, 0.001, 0.01, 0.001);

//main menu
//                                         next                    prev                    parent                  child                type                        text
MAKE_MENU_menu(Waypoint_menu,             Tasks_menu,             Serv_conf_menu,      NULL_ENTRY,             bool_true_menu,          MENU_FOLDER+MFIM,           "Waypoints"           );
    MAKE_MENU_bool(bool_true_menu,        bool_false_menu,        list_test_menu,         Waypoint_menu,          test_bool_true,          MENU_BOOL_PARAMETR+MFIM,    "BOOL TRUE:"          );
    MAKE_MENU_bool(bool_false_menu,       int_test_menu,          bool_true_menu,         Waypoint_menu,          test_bool_false,         MENU_BOOL_PARAMETR,         "BOOL FALSE:"         );
    MAKE_MENU_int(int_test_menu,          int_ro_test_menu,       bool_false_menu,        Waypoint_menu,          int_ts,                  MENU_INT_PARAMETR,          "INT PARAMETR:"       );
    MAKE_MENU_int(int_ro_test_menu,       float_test_menu,        int_test_menu,          Waypoint_menu,          int_ts,                  MENU_INT_PARAMETR + ROI,    "INT RO PARAMETR:"    );
    MAKE_MENU_float(float_test_menu,      list_test_menu,         int_ro_test_menu,       Waypoint_menu,          float_ts,                MENU_FLOAT_PARAMETR,        "vario LPF:"     );
    MAKE_MENU_list(list_test_menu,        bool_true_menu,         float_test_menu,        Waypoint_menu,          QFN_FROM_GPS,            MENU_FROM_LIST_PARAMETR,    "LIST PARAMETR:"      );
MAKE_MENU_menu(Tasks_menu,            Task_navigator,         Waypoint_menu,          NULL_ENTRY,             NULL_ENTRY,              MENU_FOLDER,                "Tasks"               );
MAKE_MENU_menu(Task_navigator,        Flight_log_menu,        Tasks_menu,             NULL_ENTRY,             NULL_ENTRY,              MENU_FOLDER,                "Task navigator"      );
MAKE_MENU_menu(Flight_log_menu,       Device_settings_menu,   Task_navigator,         NULL_ENTRY,             NULL_ENTRY,              MENU_FOLDER,                "Flight log"          );

MAKE_MENU_menu(Device_settings_menu,      Nav_settings_menu,      Flight_log_menu,        NULL_ENTRY,             Acoustic_vario,           MENU_FOLDER+MFIM,          "Device settings"     );
    MAKE_MENU_menu(Acoustic_vario,        Set_alti_menu,          mag_calib,        Device_settings_menu,     NULL_ENTRY,           MENU_FOLDER,                       "Acoustic_vario"     );
        //-----------------------
            MAKE_PRGM_PARAMETR(audio_vario_profile_setup_exec, audio_vario_setup_init);
        MAKE_MENU_prgm(audio_vario_profile_setup, audio_vario_filter_setup, audio_vario_filter_setup, Acoustic_vario, audio_vario_setup_exec, MENU_PROGRAM,                "Vario sound profile");
        //-----------------------
            MAKE_PRGM_PARAMETR(audio_vario_filter_setup_exec, audio_vario_setup_init);
        MAKE_MENU_prgm(audio_vario_filter_setup,  audio_vario_profile_setup, audio_vario_profile_setup, Acoustic_vario, audio_vario_filter_setup_exec, MENU_PROGRAM,       "Vario sound filter");

        MAKE_PRGM_PARAMETR(file_explorer_exec, file_explorer_init);
    MAKE_MENU_prgm(File_explorer,          Gps_monitor,            Serv_conf_menu,            NULL_ENTRY,             file_explorer_exec,      MENU_PROGRAM,               "File manager");

        MAKE_PRGM_PARAMETR(gps_monitor_exec, gps_monitor_init);
    MAKE_MENU_prgm(Gps_monitor,            audio_vario_setup,      File_explorer,             NULL_ENTRY,             gps_monitor_exec,        MENU_PROGRAM,               "GPS monitor");


    MAKE_MENU_menu(Set_alti_menu,         Time_menu,              Acoustic_vario,         Device_settings_menu,   qnf_f_param,                MENU_FOLDER+MFIM,           "Set Altimetr"        );
        MAKE_MENU_float(qnf_f_param,      gps_l_param,            gps_l_param,            Set_alti_menu,          QFN,                     MENU_FLOAT_PARAMETR+MFIM,   "QNF: "               );
        MAKE_MENU_list(gps_l_param,       qnf_f_param,            qnf_f_param,            Set_alti_menu,          QFN_FROM_GPS,            MENU_FROM_LIST_PARAMETR,    "From GPS:"           );
    MAKE_MENU_menu(Time_menu,             VarAc_menu,             Set_alti_menu,          Device_settings_menu,   NULL_ENTRY,              MENU_FOLDER,                "Time"                );
    MAKE_MENU_menu(VarAc_menu,            Alerts_menu,            Time_menu,              Device_settings_menu,   NULL_ENTRY,              MENU_FOLDER,                "Vario Acoustics"     );
    MAKE_MENU_menu(Alerts_menu,           Adv_feat_menu,          VarAc_menu,             Device_settings_menu,   NULL_ENTRY,              MENU_FOLDER,                "Alerts"              );
    MAKE_MENU_menu(Adv_feat_menu,         Trace_menu,             Alerts_menu,            Device_settings_menu,   NULL_ENTRY,              MENU_FOLDER,                "Advance features"    );
    MAKE_MENU_menu(Trace_menu,            Lang_Units_menu,        Adv_feat_menu,          Device_settings_menu,   NULL_ENTRY,              MENU_FOLDER,                "Trace"               );
    MAKE_MENU_menu(Lang_Units_menu,       mag_calib,              Trace_menu,             Device_settings_menu,   NULL_ENTRY,              MENU_FOLDER,                "Language/Units"      );
        MAKE_PRGM_PARAMETR(mag_calib_exec, calibrate_magnetometer_init);
    MAKE_MENU_prgm(mag_calib,          Set_alti_menu,          Lang_Units_menu,           Device_settings_menu,   mag_calib_exec,          MENU_PROGRAM,               "Mag Calibrate");   

MAKE_MENU_menu(Nav_settings_menu,      GSM_mon_menu,           Device_settings_menu,      NULL_ENTRY,             NULL_ENTRY,              MENU_FOLDER,                "Navigation Settings" );
MAKE_MENU_menu(GSM_mon_menu,           Serv_conf_menu,         Nav_settings_menu,         NULL_ENTRY,             NULL_ENTRY,              MENU_FOLDER,                "GSM monitor"         );
MAKE_MENU_menu(Serv_conf_menu,         Waypoint_menu,          GSM_mon_menu,              NULL_ENTRY,             NULL_ENTRY,              MENU_FOLDER,                "Server configuration");    

//menu itils

menu_Item_t *current_Item_menu = &NULL_ENTRY;
bool item_edit = false;
void Draw_item(int8_t shift)
{
    menu_Item_t *menu_Item = current_Item_menu;
    char tmp_str[11];
    //find item
    if(shift<0){
        
        for(int8_t i=0;i>shift;i--){
            if(menu_Item->previous != &NULL_ENTRY){
                menu_Item = menu_Item->previous;
            }else{
                return;
            }
        }
    }
    if(shift>0){
        for(int8_t i=0;i<shift;i++){
            if(menu_Item->next != &NULL_ENTRY){
                menu_Item = menu_Item->next;
            }else{
                return;
            }
        }
    }
    //paint item
    uint16_t string_x = 0;
    uint8_t string_y = 103;
    string_y += shift * 27;
    UG_PutString(3,string_y,(char*)menu_Item->text);// paint name
    string_x = menu_Item->item_type & 0x40;
    if(string_x){UG_DrawMesh(3,string_y+1,361,string_y+26, UG_BLACK);}
    string_x = menu_Item->item_type & 0x3f;
    switch (string_x){   //type indicate
        case MENU_FOLDER:
            UG_PutString(347,string_y, ">");        
            break;
        case MENU_PROGRAM:
            UG_PutString(347,string_y, "*");
            break;
        case MENU_BOOL_PARAMETR:
            if(*((menu_bool_parametr_t *)menu_Item->child)->parametr){//true
                UG_FillRoundFrame(317, string_y+1, 360, string_y + 25, 12, UG_BLACK);
                UG_FillCircle(348, string_y+13, 9, UG_WHITE);
            }else{//false
                UG_DrawRoundFrame(317, string_y+1, 360, string_y + 25, 12, UG_BLACK);
                UG_FillCircle(329, string_y+13, 10, UG_BLACK);
            }        
            break;
        case MENU_INT_PARAMETR:
            sprintf(tmp_str,"%d", (*((menu_int_parametr_t *)menu_Item->child)->parametr));
            string_x = 359 - (16 * strlen(tmp_str));
            UG_PutString(string_x, string_y,tmp_str);
            break;
        case MENU_FLOAT_PARAMETR:
            sprintf(tmp_str,"%.2f", (*((menu_float_parametr_t *)menu_Item->child)->parametr));
            string_x = 359 - (16 * strlen(tmp_str));
            UG_PutString(string_x, string_y,tmp_str);
            break;
        case MENU_FROM_LIST_PARAMETR:
            sprintf(tmp_str,"%s", (((menu_from_list_parametr_t *)menu_Item->child)->list[*((menu_from_list_parametr_t *)menu_Item->child)->parametr]));
            string_x = 359 - (16 * strlen(tmp_str));
            UG_PutString(string_x, string_y,tmp_str);
            break;    
        default:
            break;
    }
}

uint8_t item_edit_mode = ITEM_EDIT_MODE_STEP;
void DrawIntEditor(menu_int_parametr_t *parametr)
{
    char tmp_str[10];
    UG_DrawMesh(1,48,364,239,UG_BLACK);
    sprintf(tmp_str,"%d", parametr->max_value);
    uint8_t max_len = strlen(tmp_str)+5;
    sprintf(tmp_str,"%d", parametr->min_value);
    uint8_t min_len = strlen(tmp_str)+5;

    uint8_t total_len = max_len;
    if(max_len < min_len)
        total_len = min_len;

    UG_FillFrame(364-(total_len*16)-4, 47, 364, 155, UG_WHITE);
    UG_DrawFrame(364-(total_len*16)-5, 46, 364, 156, UG_BLACK);
    UG_PutString(364-(total_len*16)-2, 49,  "MAX:");
    UG_PutString(364-(total_len*16)-2, 76,  "MIN:");
    UG_PutString(364-(total_len*16)-2, 103, "VAL:");
    UG_PutString(364-(total_len*16)-2, 130, "MODE:");
    sprintf(tmp_str,"%d", parametr->max_value);
    UG_PutString(364-((max_len-5)*16)-2, 49, tmp_str);
    sprintf(tmp_str,"%d", parametr->min_value);
    UG_PutString(364-((min_len-5)*16)-2, 76, tmp_str);
    sprintf(tmp_str,"%d", *parametr->parametr);
    max_len = strlen(tmp_str);
    UG_PutString(364-(max_len*16)-2, 103, tmp_str);

    switch (item_edit_mode){
        case ITEM_EDIT_MODE_STEP:
            UG_PutString(364-16-2, 130, "S");
            break;
        case ITEM_EDIT_MODE_INPUT:
            UG_PutString(364-16-2, 130, "I");
            break;        
        default:
            break;
    }

    // if(max_len > min_len){
        // UG_FillFrame(364-(max_len*16)-4, 47, 364, 155, UG_WHITE);
        // UG_DrawFrame(364-(max_len*16)-5, 46, 364, 156, UG_BLACK);
        // UG_PutString(364-(max_len*16)-2, 49,  "MAX:");
        // UG_PutString(364-(max_len*16)-2, 76,  "MIN:");
        // UG_PutString(364-(max_len*16)-2, 103, "VAL:");
        // UG_PutString(364-(max_len*16)-2, 130, "MODE:");
        // sprintf(tmp_str,"%d", parametr->max_value);
        // UG_PutString(364-((max_len-5)*16)-2, 49, tmp_str);
        // sprintf(tmp_str,"%d", parametr->min_value);
        // UG_PutString(364-((min_len-5)*16)-2, 76, tmp_str);
        // sprintf(tmp_str,"%d", *parametr->parametr);
        // max_len = strlen(tmp_str);
        // UG_PutString(364-(max_len*16)-2, 103, tmp_str);
        // switch (item_edit_mode){
        // case ITEM_EDIT_MODE_STEP:
        //     UG_PutString(364-16-2, 130, "S");
        //     break;
        // case ITEM_EDIT_MODE_INPUT:
        //     UG_PutString(364-16-2, 130, "I");
        //     break;        
        // default:
        //     break;
        // }
    // }else{
        // UG_FillFrame(364-(min_len*16)-4, 47, 364, 155, UG_WHITE);
        // UG_DrawFrame(364-(min_len*16)-5, 46, 364, 156, UG_BLACK);
        // UG_PutString(364-(min_len*16)-2, 49,  "MAX:");
        // UG_PutString(364-(min_len*16)-2, 76,  "MIN:");
        // UG_PutString(364-(min_len*16)-2, 103, "VAL:");
        // UG_PutString(364-(min_len*16)-2, 130, "MODE:");
        // sprintf(tmp_str,"%d", parametr->max_value);
        // UG_PutString(364-((max_len-5)*16)-2, 49, tmp_str);
        // sprintf(tmp_str,"%d", parametr->min_value);
        // UG_PutString(364-((min_len-5)*16)-2, 76, tmp_str);
        // sprintf(tmp_str,"%d", *parametr->parametr);
        // max_len = strlen(tmp_str);
        // UG_PutString(364-(max_len*16)-2, 103, tmp_str);
        // UG_PutString(364-16-2, 130, "S");
    // }
}

void DrawFloatEditor(menu_float_parametr_t *parametr)
{
    char tmp_str[10];
    UG_DrawMesh(1,48,364,239,UG_BLACK);
    sprintf(tmp_str,"%.2f", parametr->max_value);
    uint8_t max_len = strlen(tmp_str)+5;
    sprintf(tmp_str,"%.2f", parametr->min_value);
    uint8_t min_len = strlen(tmp_str)+5;

    uint8_t total_len = max_len;
    if(max_len < min_len)
        total_len = min_len;

    UG_FillFrame(364-(total_len*16)-4, 47, 364, 155, UG_WHITE);
    UG_DrawFrame(364-(total_len*16)-5, 46, 364, 156, UG_BLACK);
    UG_PutString(364-(total_len*16)-2, 49,  "MAX:");
    UG_PutString(364-(total_len*16)-2, 76,  "MIN:");
    UG_PutString(364-(total_len*16)-2, 103, "VAL:");
    UG_PutString(364-(total_len*16)-2, 130, "MODE:");
    sprintf(tmp_str,"%.2f", parametr->max_value);
    UG_PutString(364-((max_len-5)*16)-2, 49, tmp_str);
    sprintf(tmp_str,"%.2f", parametr->min_value);
    UG_PutString(364-((min_len-5)*16)-2, 76, tmp_str);
    sprintf(tmp_str,"%.2f", *parametr->parametr);
    max_len = strlen(tmp_str);
    UG_PutString(364-(max_len*16)-2, 103, tmp_str);
    // UG_PutString(364-16-2, 130, "S");
    switch (item_edit_mode){
        case ITEM_EDIT_MODE_STEP:
            UG_PutString(364-16-2, 130, "S");
            break;
        case ITEM_EDIT_MODE_INPUT:
            UG_PutString(364-16-2, 130, "I");
            break;        
        default:
            break;
    }
        
    // if(max_len > min_len){
        // UG_FillFrame(364-(max_len*16)-4, 47, 364, 155, UG_WHITE);
        // UG_DrawFrame(364-(max_len*16)-5, 46, 364, 156, UG_BLACK);
        // UG_PutString(364-(max_len*16)-2, 49,  "MAX:");
        // UG_PutString(364-(max_len*16)-2, 76,  "MIN:");
        // UG_PutString(364-(max_len*16)-2, 103, "VAL:");
        // UG_PutString(364-(max_len*16)-2, 130, "MODE:");
        // sprintf(tmp_str,"%.2f", parametr->max_value);
        // UG_PutString(364-((max_len-5)*16)-2, 49, tmp_str);
        // sprintf(tmp_str,"%.2f", parametr->min_value);
        // UG_PutString(364-((min_len-5)*16)-2, 76, tmp_str);
        // sprintf(tmp_str,"%.2f", *parametr->parametr);
        // max_len = strlen(tmp_str);
        // UG_PutString(364-(max_len*16)-2, 103, tmp_str);
        // UG_PutString(364-16-2, 130, "S");
    // }else{
    //     UG_FillFrame(364-(min_len*16)-4, 47, 364, 155, UG_WHITE);
    //     UG_DrawFrame(364-(min_len*16)-5, 46, 364, 156, UG_BLACK);
    //     UG_PutString(364-(min_len*16)-2, 49,  "MAX:");
    //     UG_PutString(364-(min_len*16)-2, 76,  "MIN:");
    //     UG_PutString(364-(min_len*16)-2, 103, "VAL:");
    //     UG_PutString(364-(min_len*16)-2, 130, "MODE:");
    //     sprintf(tmp_str,"%.2f", parametr->max_value);
    //     UG_PutString(364-((max_len-5)*16)-2, 49, tmp_str);
    //     sprintf(tmp_str,"%.2f", parametr->min_value);
    //     UG_PutString(364-((min_len-5)*16)-2, 76, tmp_str);
    //     sprintf(tmp_str,"%.2f", *parametr->parametr);
    //     max_len = strlen(tmp_str);
    //     UG_PutString(364-(max_len*16)-2, 103, tmp_str);
    //     UG_PutString(364-16-2, 130, "S");
    // }
}

void DrawListCheis(menu_from_list_parametr_t *parametr)
{
    uint8_t count = 0;
    uint8_t max_len =0;
    UG_DrawMesh(1,48,364,239,UG_BLACK);
    while((*parametr->list[count]) != '\0'){
        if(max_len < strlen(parametr->list[count])) max_len = strlen(parametr->list[count]);
        count++;  
    }
    if(*parametr->parametr < 0) *parametr->parametr = 0;
    if(*parametr->parametr > (count - 1)) *parametr->parametr = count - 1;
    UG_FillFrame(364-(max_len*16)-4, 59, 364, 174, UG_WHITE);//frame
    UG_DrawFrame(364-(max_len*16)-5, 58, 364, 175, UG_BLACK);
    UG_DrawRoundFrame(364-(max_len*16)-2,101,362,131,10,UG_BLACK);//marker
    if(*parametr->parametr > 1){//active arrou up
        UG_DrawLine(364-(max_len*16),     74, 361,                  74, 100, 1, UG_BLACK);
        UG_DrawLine(364-(max_len*16),     74, (361-(max_len*16)/2), 63, 100, 1, UG_BLACK);
        UG_DrawLine((361-(max_len*16)/2), 63, 361,                  74, 100, 1, UG_BLACK);    
    }
    if((count - *parametr->parametr) > 2){//active arrou down
        UG_DrawLine(364-(max_len*16),     159, 361,                  159, 100, 1, UG_BLACK);
        UG_DrawLine(364-(max_len*16),     159, (361-(max_len*16)/2), 170, 100, 1, UG_BLACK);
        UG_DrawLine((361-(max_len*16)/2), 170, 361,                  159, 100, 1, UG_BLACK);    
    }
    UG_PutString(364-(max_len*16)-1, 103, parametr->list[*parametr->parametr]);  
    if(*parametr->parametr > 0){
        UG_PutString(364-(max_len*16)-1, 76, parametr->list[*parametr->parametr - 1]);  
    }
    if(*parametr->parametr < count){
        UG_PutString(364-(max_len*16)-1, 130, parametr->list[*parametr->parametr + 1]);  
    }
}

uint8_t DrawStringEditor(uint8_t key)
{
    return 0;
}

void Draw_menu(void)
{
    //drawing menu
    UG_FontSelect(&FONT_16X26);
    UG_FontSetHSpace(0);
    UG_FillFrame(0,21,364,48,UG_BLACK);
    if(current_Item_menu == &NULL_ENTRY){//menu enter point 
        current_Item_menu = &Waypoint_menu;
    }
    //header
    UG_SetBackcolor(UG_BLACK);
    UG_SetForecolor(UG_WHITE);
    if(current_Item_menu->parent == &NULL_ENTRY){
        UG_PutString(3,22,"Main menu");
    }else{
        UG_PutString(3,22, (char*)((menu_Item_t*)current_Item_menu->parent)->text);
    }
    UG_SetBackcolor(UG_WHITE);
    UG_SetForecolor(UG_BLACK);
    //menu list
    menu_Item_t *menu_Item = current_Item_menu;
    //calculate items 
    while(menu_Item->item_type < 128){ // go to start list
        menu_Item = menu_Item->next;
    }
    uint8_t item_count = 1;
    menu_Item = menu_Item->next;
    while(menu_Item->item_type < 128){ // counting items
        menu_Item = menu_Item->next;
        ++item_count;
    }
    if(item_count > 7) item_count = 7;
    switch (item_count){
        case 7: Draw_item(4);
        case 6: Draw_item(3);
        case 5: Draw_item(-2);
        case 4: Draw_item(2);
        case 3: Draw_item(-1);
        case 2: Draw_item(1);        
            break;
        default:
            break;
    }
    Draw_item(0);
    UG_DrawRoundFrame(1,101,363,131,10,UG_BLACK);

    if(item_edit){
        switch(current_Item_menu->item_type){
        case MENU_INT_PARAMETR:
            DrawIntEditor((menu_int_parametr_t *)current_Item_menu->child);
            break;
        case MENU_FLOAT_PARAMETR:
            DrawFloatEditor((menu_float_parametr_t *)current_Item_menu->child);
            break;
        case MENU_FROM_LIST_PARAMETR:
            DrawListCheis((menu_from_list_parametr_t *)current_Item_menu->child);
            break;        
        default:
            break;
        }
    }
}

void menu_item_up(void)
{
    current_Item_menu = current_Item_menu->previous;
}

void menu_item_down(void)
{
    current_Item_menu = current_Item_menu->next;
}

void menu_item_enter(void)
{
    uint8_t tmp;
    if(current_Item_menu->child != &NULL_ENTRY){
        tmp = current_Item_menu->item_type & 0x7f;
        switch(tmp){
            case MENU_FOLDER:
                current_Item_menu = current_Item_menu->child;
                break;
            case MENU_BOOL_PARAMETR:
                if(*((menu_bool_parametr_t *)current_Item_menu->child)->parametr) *((menu_bool_parametr_t *)current_Item_menu->child)->parametr = false;
                else *((menu_bool_parametr_t *)current_Item_menu->child)->parametr = true;
                break;
            case MENU_INT_PARAMETR:
                DrawIntEditor(((menu_int_parametr_t *)current_Item_menu->child));
                system_state.keybord.settings = &keybord_menu_editor_mode_s;
                item_edit = true;
                break;
            case MENU_FLOAT_PARAMETR:
                DrawFloatEditor(((menu_float_parametr_t *)current_Item_menu->child));
                system_state.keybord.settings = &keybord_menu_editor_mode_s;
                item_edit = true;
                break;
            case MENU_FROM_LIST_PARAMETR:
                DrawListCheis(((menu_from_list_parametr_t *)current_Item_menu->child));
                system_state.keybord.settings = &keybord_menu_editor_mode_s;
                item_edit = true;
                break;
            case MENU_PROGRAM:
                void (*exec)(void);
                exec = *(menu_prgm_parametr_t *)current_Item_menu->child;
                exec();
                break;
            default:
                break;                            
        }
    }
}

void menu_item_back(void)
{
    if(current_Item_menu->parent != &NULL_ENTRY){
        current_Item_menu = current_Item_menu->parent;
    }else{
        current_Item_menu = &NULL_ENTRY;
        system_state.keybord.settings = &keybord_main_screen;
        system_state.curent_screen = system_state.main_screen_back;
    }
}

//
void menu_editor_inc_s(void)
{
    switch(current_Item_menu->item_type){
        case MENU_INT_PARAMETR:
            if(*((menu_int_parametr_t *)current_Item_menu->child)->parametr < ((menu_int_parametr_t *)current_Item_menu->child)->max_value)
               *((menu_int_parametr_t *)current_Item_menu->child)->parametr = *((menu_int_parametr_t *)current_Item_menu->child)->parametr + \
                ((menu_int_parametr_t *)current_Item_menu->child)->step;
            break;
        case MENU_FLOAT_PARAMETR:
            if(*((menu_float_parametr_t *)current_Item_menu->child)->parametr < ((menu_float_parametr_t *)current_Item_menu->child)->max_value)
               *((menu_float_parametr_t *)current_Item_menu->child)->parametr = *((menu_float_parametr_t *)current_Item_menu->child)->parametr + \
                ((menu_float_parametr_t *)current_Item_menu->child)->step;
            break;
        case MENU_FROM_LIST_PARAMETR:
            if(*((menu_from_list_parametr_t *)current_Item_menu->child)->parametr > 0)
               *((menu_from_list_parametr_t *)current_Item_menu->child)->parametr = *((menu_from_list_parametr_t *)current_Item_menu->child)->parametr - 1;
            break;
    }
}

void menu_editor_dec_s(void)
{
    switch(current_Item_menu->item_type){
        case MENU_INT_PARAMETR:
            if(*((menu_int_parametr_t *)current_Item_menu->child)->parametr > ((menu_int_parametr_t *)current_Item_menu->child)->min_value)
               *((menu_int_parametr_t *)current_Item_menu->child)->parametr = *((menu_int_parametr_t *)current_Item_menu->child)->parametr - \
                ((menu_int_parametr_t *)current_Item_menu->child)->step;
            break;
        case MENU_FLOAT_PARAMETR:
            if(*((menu_float_parametr_t *)current_Item_menu->child)->parametr > ((menu_float_parametr_t *)current_Item_menu->child)->min_value)
               *((menu_float_parametr_t *)current_Item_menu->child)->parametr = *((menu_float_parametr_t *)current_Item_menu->child)->parametr - \
                ((menu_float_parametr_t *)current_Item_menu->child)->step;
            break;
        case MENU_FROM_LIST_PARAMETR:
            *((menu_from_list_parametr_t *)current_Item_menu->child)->parametr = *((menu_from_list_parametr_t *)current_Item_menu->child)->parametr + 1;
            break;
    }

}

void menu_editor_inc_i(void)
{

}

void menu_editor_dec_i(void)
{

}

void menu_editor_next(void)
{

}

void menu_editor_prew(void)
{

}

void menu_editor_aplay(void)
{
    system_state.keybord.settings = &keybord_menu_screen;
    item_edit = false;
}

void menu_editor_back(void)
{
    system_state.keybord.settings = &keybord_menu_screen;
    item_edit = false;
}

void menu_editor_mode(void)
{
  
}
