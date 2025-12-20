#ifndef __adc_H__
#define __adc_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"
void ADC1_Init(void);
uint16_t ADC1_read(void);

#ifdef __cplusplus
}
#endif

#endif /* __adc_H__ */