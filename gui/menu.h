#ifndef _MENU_H_
#define _MENU_H_
#include <stdint.h>
#include <stdbool.h>

#ifndef NULL
   #define NULL ((void*) 0)
#endif

typedef const struct{
    void *next;
    void *previous;
    void *parent;
    void *child;
    uint8_t item_type;
    const char text[];
}menu_Item_t;

#define MFIM    (128)//marker for first item in menu
#define ROI     (64) //read onli parametr
#define IVF     (32) //item visible float
enum {
    MENU_FOLDER = 0,
    MENU_PROGRAM,
    MENU_BOOL_PARAMETR,
    MENU_INT_PARAMETR,
    MENU_FLOAT_PARAMETR,
    MENU_FROM_LIST_PARAMETR,
};

enum {
    ITEM_EDIT_MODE_STEP = 0,
    ITEM_EDIT_MODE_INPUT,
};

typedef const struct{
    bool *parametr;
    bool default_value;
}menu_bool_parametr_t;

typedef const struct{
    int *parametr;
    int max_value;
    int min_value;
    int default_value;
    int step;
}menu_int_parametr_t;

typedef const struct{
    float *parametr;
    float max_value;
    float min_value;
    float default_value;
    float step;
}menu_float_parametr_t;

typedef const struct{
    int  *parametr;
    int  devaul_value;
    char *list[];        
}menu_from_list_parametr_t;

typedef void (* const menu_prgm_parametr_t)(void);
//
#define MAKE_MENU_menu(Name, Next, Previous, Parent, Child, Type, Text)\
    extern menu_Item_t Next; extern menu_Item_t Previous; extern menu_Item_t Parent; extern menu_Item_t Child;\
    menu_Item_t Name = {(void*)&Next, (void*)&Previous, (void*)&Parent, (void*)&Child, Type, {Text}}

#define MAKE_MENU_bool(Name, Next, Previous, Parent, Child, Type, Text)\
    extern menu_Item_t Next; extern menu_Item_t Previous; extern menu_Item_t Parent; extern menu_bool_parametr_t Child;\
    menu_Item_t Name = {(void*)&Next, (void*)&Previous, (void*)&Parent, (void*)&Child, Type, {Text}}    

#define MAKE_MENU_int(Name, Next, Previous, Parent, Child, Type, Text)\
    extern menu_Item_t Next; extern menu_Item_t Previous; extern menu_Item_t Parent; extern menu_int_parametr_t Child;\
    menu_Item_t Name = {(void*)&Next, (void*)&Previous, (void*)&Parent, (void*)&Child, Type, {Text}}        

#define MAKE_MENU_float(Name, Next, Previous, Parent, Child, Type, Text)\
    extern menu_Item_t Next; extern menu_Item_t Previous; extern menu_Item_t Parent; extern menu_float_parametr_t Child;\
    menu_Item_t Name = {(void*)&Next, (void*)&Previous, (void*)&Parent, (void*)&Child, Type, {Text}}    

#define MAKE_MENU_list(Name, Next, Previous, Parent, Child, Type, Text)\
    extern menu_Item_t Next; extern menu_Item_t Previous; extern menu_Item_t Parent; extern menu_from_list_parametr_t Child;\
    menu_Item_t Name = {(void*)&Next, (void*)&Previous, (void*)&Parent, (void*)&Child, Type, {Text}}            

#define MAKE_MENU_prgm(Name, Next, Previous, Parent, Child, Type, Text)\
    extern menu_Item_t Next; extern menu_Item_t Previous; extern menu_Item_t Parent; extern menu_prgm_parametr_t Child;\
    menu_Item_t Name = {(void*)&Next, (void*)&Previous, (void*)&Parent, (void*)&Child, Type, {Text}}        
//
#define MAKE_BOOL_PARAMETR(Name, Parametr,Default)\
    menu_bool_parametr_t Name = {(void*)&Parametr, Default}

#define MAKE_INT_PARAMETR(Name, Parametr, MAX, MIN, Default, Step)\
    menu_int_parametr_t Name = {(void*)&Parametr, MAX, MIN, Default, Step}

#define MAKE_FLOAT_PARAMETR(Name, Parametr, MAX, MIN, Default, Step)\
    menu_float_parametr_t Name = {(void*)&Parametr, MAX, MIN, Default, Step}    

#define MAKE_LIST_PARAMETR(Name, Parametr, Default, List)\
    menu_from_list_parametr_t Name = {(void*)&Parametr, Default, {List}}

#define MAKE_PRGM_PARAMETR(Name, Pointer)\
    menu_prgm_parametr_t Name = Pointer

void Draw_menu(void);



#endif