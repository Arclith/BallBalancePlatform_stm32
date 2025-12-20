#ifndef __max7219_H__
#define __max7219_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

typedef struct{
    uint16_t CS;
    GPIO_TypeDef *GPIOx;
}max7219_struct_t;

void max7219_init(max7219_struct_t *max7219);
void max7219_write(max7219_struct_t *max7219,uint8_t reg,uint8_t val);

#ifdef __cplusplus
}
#endif

#endif /* __max7219_H__ */