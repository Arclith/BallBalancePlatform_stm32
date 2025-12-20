#ifndef __BUZZER_H__
#define __BUZZER_H__

#include "stm32f1xx_hal.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    GPIO_TypeDef *GPIOx;
    uint16_t GPIO_pin;
    uint16_t frequency;
} buzzer_t;

void Buzzer_Init(buzzer_t *buzzer);
void Buzzer_Start(uint16_t frequency);
void Buzzer_Stop(void);
void Buzzer_Running(uint16_t running_time_ms, uint16_t frequency);

#ifdef __cplusplus
}
#endif

#endif /* __MODULE_H__ */