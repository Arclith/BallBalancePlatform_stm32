#ifndef __oled_H__
#define __oled_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

#define RB_OLED_SIZE 1000
#define OLED_READ_BUFF_SIZE 150

void oled_init();
void oled_write(const uint8_t *str);
void oled_set_cursor(uint8_t row,uint8_t col);
void oled_write_at(uint8_t row,uint8_t col,const uint8_t *str);
void oled_clear(void);

extern I2C_HandleTypeDef hi2c1;
#ifdef __cplusplus
}
#endif

#endif /* __oled_H__ */