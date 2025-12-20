#ifndef __serial_H__
#define __serial_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

void USART1_Init(void);
void USART1_TranStr(uint8_t* str);

#ifdef __cplusplus
}
#endif

#endif /* __serial_H__ */