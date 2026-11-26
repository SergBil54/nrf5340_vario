#include "file_explorer.h"
#include "vario_state.h"
#include "app_gui.h"
#include <zephyr/fs/fs.h>
#include <ff.h>
#include <zephyr/logging/log.h>
#include <string.h>
#include "audio_datapath.h"

LOG_MODULE_REGISTER(file_explorer);

enum{
    NONE_OPT=0,
    COPY_OPT,
    CUT_OPT,
    PASTE_OPT,
    DELETE_OPT,
    RENAME_OPT,
};

typedef struct {
    char file_name[32]; /* Буфер с запасом под имена файлов и дисков */
    uint8_t type;
} file_list_item_t;

char current_directory[120];
char selected_file[132];
uint8_t current_items_count;
uint8_t current_index;
uint8_t current_index_ofset;
uint8_t visible_index;
bool file_options_flag = false;
int option_action = NONE_OPT;

struct fs_dir_t dirp;
static struct fs_dirent entry;

bool need_update = true;
file_list_item_t visible_items[7]; 

void file_explorer_key_up(void);
void file_explorer_key_enter(void);
void file_explorer_key_options(void);
void file_explorer_key_exit(void);
void file_explorer_key_down(void);

keybord_settings_t keybord_file_explorer = {
	.up_click_content_type =    PICT_CONT, .up_click_content.pict = &arrow_up_icon,	.up_click_cb = file_explorer_key_up,
    .up_1s_click_content_type = TEXT_CONT, .up_1s_click_content.text = 	"",	        .up_1s_click_cb = NULL,
    .up_3s_click_content_type = TEXT_CONT, .up_3s_click_content.text = 	"",	        .up_3s_click_cb = NULL,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict =    &enter_icon,.enter_click_cb = file_explorer_key_enter,
    .enter_1s_click_content_type = TEXT_CONT, .enter_1s_click_content.text = "OPT",	     .enter_1s_click_cb = file_explorer_key_options,
    .enter_3s_click_content_type = PICT_CONT, .enter_3s_click_content.pict = &back_icon, .enter_3s_click_cb = file_explorer_exit,

    .down_click_content_type =    PICT_CONT, .down_click_content.pict = &arrow_down_icon,	.down_click_cb = file_explorer_key_down,
    .down_1s_click_content_type = TEXT_CONT, .down_1s_click_content.text = 	"",	            .down_1s_click_cb = NULL,
    .down_3s_click_content_type = TEXT_CONT, .down_3s_click_content.text = 	"",	            .down_3s_click_cb = NULL,
};

void file_explorer_options_key_up(void);
void file_explorer_options_key_enter(void);
void file_explorer_options_exit(void);
void file_explorer_options_key_down(void);

menu_from_list_parametr_t file_explorer_options_list = {(void*)&option_action, 0, {"Copy","Cut","Paste","Delete","Rename","\0"}};
keybord_settings_t keybord_file_explorer_options = {
	.up_click_content_type =    PICT_CONT, .up_click_content.pict = &arrow_up_icon,	.up_click_cb = file_explorer_options_key_up,
    .up_1s_click_content_type = TEXT_CONT, .up_1s_click_content.text = 	"",	        .up_1s_click_cb = NULL,
    .up_3s_click_content_type = TEXT_CONT, .up_3s_click_content.text = 	"",	        .up_3s_click_cb = NULL,

    .enter_click_content_type =    PICT_CONT, .enter_click_content.pict =    &enter_icon,.enter_click_cb = file_explorer_options_key_enter,
    .enter_1s_click_content_type = PICT_CONT, .enter_1s_click_content.pict = &back_icon, .enter_1s_click_cb = file_explorer_options_exit,
    .enter_3s_click_content_type = TEXT_CONT, .enter_3s_click_content.text = "", .enter_3s_click_cb = NULL,

    .down_click_content_type =    PICT_CONT, .down_click_content.pict = &arrow_down_icon,	.down_click_cb = file_explorer_options_key_down,
    .down_1s_click_content_type = TEXT_CONT, .down_1s_click_content.text = 	"",	            .down_1s_click_cb = NULL,
    .down_3s_click_content_type = TEXT_CONT, .down_3s_click_content.text = 	"",	            .down_3s_click_cb = NULL,
};

uint16_t file_explorer_enter_to_dir(void)
{
    uint16_t counter = 0;
    int res = 0;
    fs_dir_t_init(&dirp);
    
    res = fs_opendir(&dirp, current_directory);
    if (res) {
        LOG_ERR("Error opening dir %s [%d]", current_directory, res);
        return 0;
    }
    for (;;) {
        res = fs_readdir(&dirp, &entry);
        if (res || entry.name[0] == 0) {break; }
        counter++;
    }
    fs_closedir(&dirp);
    return counter;
}

void file_explorer_back_step(void)
{
    char *last_slash = strrchr(current_directory, '/');
    if (last_slash != NULL) {
        if (last_slash == current_directory) {
            strcpy(current_directory, "/");
        } else {
            *last_slash = '\0';
        }
    }
    current_items_count = file_explorer_enter_to_dir();
    if(current_items_count > 0){
        if (strcmp(current_directory, "/") == 0) {
            --current_items_count;
        }
    }
}

void file_explorer_init(void)
{
    sprintf(current_directory, "/");
    sprintf(selected_file, "");
    current_index = 0;
    current_index_ofset = 0;
    file_options_flag = false;
    need_update = true;
    current_items_count = file_explorer_enter_to_dir();
    if(current_items_count > 0){
        --current_items_count;
    }    
    // global system settings
    system_state.keybord.settings = &keybord_file_explorer;
    exec_pointer = file_explorer_process;
    system_state.curent_screen = EXEC_SCREEN; 
}

void file_explorer_exit(void)
{
    system_state.keybord.settings = &keybord_menu_screen;
    exec_pointer = NULL;
    system_state.curent_screen = MENU_SCREEN;
}

int file_explorer_file_delet(char *file)
{
    return 0;
}

int file_explorer_file_copy(char *file)
{
    return 0;
}

int file_explorer_file_exec(char *file)
{
    return 0;
}

void file_explorer_process(void)
{
    int res;
    if (need_update) { 
        // update visible list
        visible_index = 0;
        res = fs_opendir(&dirp, current_directory);
        if (res) {
            LOG_ERR("Error opening dir %s [%d]", current_directory, res);

            fs_closedir(&dirp);
            file_explorer_back_step();
            res = fs_opendir(&dirp, current_directory);
            if (res) {
                LOG_ERR("Fatal error opening dir %s [%d]", current_directory, res);
                return;
            }
        }
        // Кнопка перехода назад если влазиет и не корень
        if (strcmp(current_directory, "/") != 0) {
            if(current_index_ofset == 0){
                visible_items[0].type = FS_DIR_ENTRY_DIR;
                strcpy(visible_items[0].file_name, "..");
                ++visible_index;
            }
        }
        // offset list
        for(uint8_t i=0; i<(current_index_ofset-1); ++i){
            res = fs_readdir(&dirp, &entry);
            if (res || entry.name[0] == 0) { 
                break; 
            }
        }
        // buid list
        for (uint8_t i=visible_index; i<7; ++i) {
            res = fs_readdir(&dirp, &entry);
            if (res || entry.name[0] == 0) {
                break;
            }            
            visible_items[i].type = entry.type;
            strncpy(visible_items[i].file_name, entry.name, sizeof(visible_items[i].file_name) - 1);
            ++visible_index;
        }
        fs_closedir(&dirp);
        need_update = false;
    }
    // header
    UG_FontSelect(&FONT_16X26);
    UG_FontSetHSpace(0);
    UG_FillFrame(0,21,364,48,UG_BLACK);
    UG_SetBackcolor(UG_BLACK);
    UG_SetForecolor(UG_WHITE);
    UG_PutString(3,22,current_directory);

    // paint list
    UG_SetBackcolor(UG_WHITE);
    UG_SetForecolor(UG_BLACK);
    uint8_t idx = 0;
    for (;;) {
        if(idx>6 || idx > visible_index-1){
            break;
        }
        UG_PutString(3, 49 + (idx * 27), visible_items[idx].file_name);
        if (visible_items[idx].type == FS_DIR_ENTRY_DIR) {
            UG_PutString(347, 49 + (idx * 27), ">");     
        }
        ++idx;
    }

    // draw index
    idx = current_index - current_index_ofset;
    UG_DrawRoundFrame(1, 47 + (idx * 27), 363, 78 + (idx * 27), 10, UG_BLACK);

    // options UI
    if (file_options_flag) {
        int *param_ptr = (int *)file_explorer_options_list.parametr;
        
        UG_DrawMesh(1,48,364,239,UG_BLACK);

        if(*param_ptr < 0) *param_ptr = 0;
        if(*param_ptr > 4) *param_ptr = 4;
        
        UG_FillFrame(364-(96)-4, 59, 364, 174, UG_WHITE);
        UG_DrawFrame(364-(96)-5, 58, 364, 175, UG_BLACK);
        UG_DrawRoundFrame(364-(96)-2,101,362,131,10,UG_BLACK);
        
        if(*param_ptr > 1){
            UG_DrawLine(364-(96),     74, 361,                  74, 100, 1, UG_BLACK);
            UG_DrawLine(364-(96),     74, (361-(96)/2), 63, 100, 1, UG_BLACK);
            UG_DrawLine((361-(96)/2), 63, 361,                  74, 100, 1, UG_BLACK);    
        }
        if((5 - *param_ptr) > 2){
            UG_DrawLine(364-(96),     159, 361,                  159, 100, 1, UG_BLACK);
            UG_DrawLine(364-(96),     159, (361-(96)/2), 170, 100, 1, UG_BLACK);
            UG_DrawLine((361-(96)/2), 170, 361,                  159, 100, 1, UG_BLACK);    
        }
        UG_PutString(364-(96)-1, 103, file_explorer_options_list.list[*param_ptr]);  
        if(*param_ptr > 0){
            UG_PutString(364-(96)-1, 76, file_explorer_options_list.list[*param_ptr - 1]);  
        }
        if(*param_ptr < 5){
            UG_PutString(364-(96)-1, 130, file_explorer_options_list.list[*param_ptr + 1]);  
        }
    }
}

void file_explorer_key_up(void)
{
    if (current_index > 0){
        --current_index;
        if(current_index-1 < current_index_ofset && current_index_ofset >0){
            current_index_ofset = current_index;
        }
        need_update = true;
    }
}

void file_explorer_key_down(void)
{
    if (current_index < current_items_count) {
        ++current_index;
        if(current_index > current_index_ofset+6){
            current_index_ofset = current_index - 6;
        }
        need_update = true;
    }
}

void file_explorer_key_enter(void)
{
    int res;
    uint8_t idx = current_index - current_index_ofset;
    if (visible_items[idx].type == FS_DIR_ENTRY_DIR) {
        //на шаг вверх
        if (strcmp(visible_items[idx].file_name, "..") == 0) {
            file_explorer_back_step();
        } else {//вход в директорию
            if (strcmp(current_directory, "/") == 0) {
                sprintf(current_directory, "/%s", visible_items[idx].file_name);
            } else {
                sprintf(current_directory, "%s/%s", current_directory, visible_items[idx].file_name);
            }
            
        }
        current_index = 0;
        current_index_ofset = 0;
        current_items_count = file_explorer_enter_to_dir();
        if(current_items_count > 0){
            if (strcmp(current_directory, "/") == 0) {
                --current_items_count;
            }
        }
        need_update = true;
    } else  if (visible_items[idx].type == FS_DIR_ENTRY_FILE) {// выполнить файл
        char file[120];
        sprintf(file, "%s/%s", current_directory, visible_items[idx].file_name);

        char *last_point = strrchr(visible_items[idx].file_name, '.');
        if (last_point != NULL) {
            ++last_point;
            if (strcmp(last_point, "wav") == 0) {//wav file
                if(audio_datapath_play_wav(file, false)){
			        LOG_WRN("play_wav error: %s", visible_items[idx].file_name);
		        }
            }else{
                LOG_WRN("Unknow file type: %s", last_point);
            }
        }
    }
}

void file_explorer_key_options(void)
{    
    system_state.keybord.settings = &keybord_file_explorer_options;
    file_options_flag = true;
}

void file_explorer_options_key_enter(void)//FIXME
{
    int *param_ptr = (int *)file_explorer_options_list.parametr;
    int current_val = *param_ptr + 1;

    if (current_val == DELETE_OPT) {
        option_action = 0;
    } else if (current_val == RENAME_OPT) {
        option_action = 0;
    } else if (current_val == PASTE_OPT) {
        option_action = 0;
    } else {
        option_action = current_val;
    }
    system_state.keybord.settings = &keybord_file_explorer;
    file_options_flag = false;
}

void file_explorer_options_exit(void)
{
    option_action = 0;
    system_state.keybord.settings = &keybord_file_explorer;
    file_options_flag = false;
}

void file_explorer_options_key_up(void)
{
    int *param_ptr = (int *)file_explorer_options_list.parametr;
    if (*param_ptr > 0) {
        (*param_ptr)--;
    }
}

void file_explorer_options_key_down(void)
{
    int *param_ptr = (int *)file_explorer_options_list.parametr;
    if (*param_ptr < 4) {
        (*param_ptr)++;
    }
}
