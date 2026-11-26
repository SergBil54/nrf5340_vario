#ifndef _LS027_H_
#define _LS027_H_
#include <stdint.h>

void ls027_init(void);
void ls027_clear(void);
void ls027_update(void);
uint8_t* ls027_get_buffer(void);
void ls027_fill_test(void);


#endif