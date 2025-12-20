#include <stm32f1xx_hal.h>
#include "peripheral_init.h"

my_hi2c_handle_t my_hi2c1 = {
    .base = {
        .count = 0,
        .mark = 1, // 标记为 I2C1
        .IT = 1,
        .DMA = 0,
    },
    .hi2c = {0},
};

void i2c_init(my_hi2c_handle_t *my_hi2c){
    

    if(my_hi2c->base.count == 0){
        if(my_hi2c->base.mark == 1){
            my_hi2c->hi2c.Instance = I2C1;
            my_hi2c->hi2c.Init.ClockSpeed = 100000;                
            my_hi2c->hi2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
            my_hi2c->hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
            if (HAL_I2C_Init(&my_hi2c->hi2c) != HAL_OK){
                rt_kprintf("I2C1 init error\n");
                return;
            }
            if(my_hi2c->base.DMA){
                __HAL_RCC_DMA1_CLK_ENABLE(); // 使能 DMA1 时钟
                
                /* 配置 I2C1_TX 对应的 DMA 通道 (DMA1 Channel 6) */
                my_hi2c->hdma_tx.Instance = DMA1_Channel6;
                my_hi2c->hdma_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;      // 传输方向：内存 -> 外设
                my_hi2c->hdma_tx.Init.PeriphInc = DMA_PINC_DISABLE;         // 外设地址不增（固定为 I2C DR 寄存器）
                my_hi2c->hdma_tx.Init.MemInc = DMA_MINC_ENABLE;             // 内存地址自增（读取数组）
                my_hi2c->hdma_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE; // 外设数据宽度：8位
                my_hi2c->hdma_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;    // 内存数据宽度：8位
                my_hi2c->hdma_tx.Init.Mode = DMA_NORMAL;                    // 普通模式（发完一次即停止）
                my_hi2c->hdma_tx.Init.Priority = DMA_PRIORITY_LOW;          // 优先级：低
                
                HAL_DMA_Init(&my_hi2c->hdma_tx);

                /* 将 DMA 句柄与 I2C 句柄关联 */
                __HAL_LINKDMA(&my_hi2c->hi2c, hdmatx, my_hi2c->hdma_tx);
            }
        }else{
            my_hi2c->hi2c.Instance = I2C2;
            my_hi2c->hi2c.Init.ClockSpeed = 100000;                
            my_hi2c->hi2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
            my_hi2c->hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
            if (HAL_I2C_Init(&my_hi2c->hi2c) != HAL_OK){
                rt_kprintf("I2C1 init error\n");
                return;
            }
        }
    }
    my_hi2c->base.count++;
}