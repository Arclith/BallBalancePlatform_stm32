#ifndef MYLIB_H
#define MYLIB_H

#include "stm32f1xx_hal.h"  // 必要 HAL 头
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// 模块可选的类型定义、结构体、宏等

void ftoa(float val,char* buf,uint8_t buf_len);
void itoa(int val,char* buf, uint8_t buf_len);

#ifdef __cplusplus
}
#endif

#endif /* MYLIB_H */