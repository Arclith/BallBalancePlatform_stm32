#ifndef __serial_H__
#define __serial_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

void UART1_Init(void);
void uart1_send_str(uint8_t* str);
void uart1_send_float(float f);
/**
 * @brief 发送任意字节到 UART1（阻塞）
 * @param buf 指向要发送的数据缓冲
 * @param len 要发送的字节长度
 */
void uart1_send_bytes(const uint8_t *buf, uint16_t len);
void hal_uart1_link(void);

#ifdef __cplusplus
}
#endif

#endif /* __serial_H__ */