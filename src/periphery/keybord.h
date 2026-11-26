#ifndef _KEYBORD_H_
#define _KEYBORD_H_

#include "ugui.h"

typedef union {
    char *text;
    UG_BMP const *pict;    
}button_content_t;

typedef struct{
    uint16_t up_click_content_type:1; uint16_t up_1s_click_content_type:1; uint16_t up_3s_click_content_type:1;
    uint16_t enter_click_content_type:1; uint16_t enter_1s_click_content_type:1; uint16_t enter_3s_click_content_type:1;
    uint16_t down_click_content_type:1; uint16_t down_1s_click_content_type:1; uint16_t down_3s_click_content_type:1;
    button_content_t up_click_content; button_content_t up_1s_click_content; button_content_t up_3s_click_content;
    button_content_t enter_click_content; button_content_t enter_1s_click_content; button_content_t enter_3s_click_content;
    button_content_t down_click_content; button_content_t down_1s_click_content; button_content_t down_3s_click_content;
    void (*up_click_cb) (void); void (*up_1s_click_cb) (void); void (*up_3s_click_cb) (void);
    void (*enter_click_cb) (void); void (*enter_1s_click_cb) (void); void (*enter_3s_click_cb) (void);
    void (*down_click_cb) (void); void (*down_1s_click_cb) (void); void (*down_3s_click_cb) (void);
}keybord_settings_t;

void keybord_task(void);

#endif