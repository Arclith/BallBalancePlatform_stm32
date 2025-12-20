#ifndef PERIPHERAL_INIT_H
#define PERIPHERAL_INIT_H

#include "stm32f1xx_hal.h"  // 必要 HAL 头
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// 模块可选的类型定义、结构体、宏等

typedef struct {
    uint8_t count:4;// 引用计数
    uint8_t mark:2;//外设号
    uint8_t IT:1; //是否使用中断
    uint8_t DMA:1;//是否使用DMA
} peripheral_base_t;

typedef struct my_hi2c {
    peripheral_base_t base;
    I2C_HandleTypeDef hi2c;
    DMA_HandleTypeDef hdma_tx; // 新增：将 DMA 句柄包含进来，确保其生命周期
}my_hi2c_handle_t;

extern my_hi2c_handle_t my_hi2c1;


void i2c_init(my_hi2c_handle_t *hi2c);

#ifdef __cplusplus
}
#endif

#endif /* PERIPHERAL_INIT_H */