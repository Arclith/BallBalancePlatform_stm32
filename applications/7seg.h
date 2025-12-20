#ifndef __7seg_H__
#define __7seg_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"
#include "max7219.h"

typedef max7219_struct_t seg7_struct_t;

void seg7_init(seg7_struct_t *seg7);
void seg7_showStrNumber(seg7_struct_t *seg7,uint8_t *str);


#ifdef __cplusplus
}
#endif

#endif /* __7seg_H__ */