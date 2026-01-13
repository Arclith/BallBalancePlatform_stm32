#ifndef __serial_H__
#define __serial_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

void UART1_Init(void);
void uart1_send_str(uint8_t* str);
void uart1_send_float(float f);
void hal_uart1_link(void);

#ifdef __cplusplus
}
#endif

#endif /* __serial_H__ */