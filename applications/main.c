/*
 * Copyright (c) 2006-2025, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-12-13     RT-Thread    first version
 */

#include <rtthread.h>
#include "serial.h"

#define DBG_TAG "main"
#define DBG_LVL DBG_LOG
#include <rtdbg.h>
#include "oled.h"

#include "stm32f1xx_hal.h"   // 或你的 HAL 头
#include <stdint.h>
#include "mpu6050.h"
#include "servo.h"
#include "encoder.h"
#include "mylib.h"


uint32_t board_flash_size_bytes(void)
{
    // FLASH_SIZE_DATA_REGISTER 在 stm32f1xx_hal_flash_ex.h 中定义为 0x1FFFF7E0U
    uint16_t flash_kb = *(uint16_t *)FLASH_SIZE_DATA_REGISTER;
    if (flash_kb == 0)
    {
        // 出错 / 未知值，返回 0 以示失败
        return 0;
    }
    return (uint32_t)flash_kb * 1024U;
}

/* 调试打印示例（RT-Thread） */
void print_flash_info(void)
{
    uint32_t bytes = board_flash_size_bytes();
    if (bytes == 0)
    {
        LOG_W("Flash size: unknown (read 0)");
    }
    else
    {
        LOG_I("Flash size: %u bytes (%u KB)", bytes, (unsigned)(bytes / 1024U));
    }
}




int main(void){  
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
    hal_uart1_link();
    oled_init();
    oled_set_cursor(1,1);
    print_flash_info();
    servo_init();
    encoder_init();
    
    // 初始化 MPU6050 句柄并配置量程
    mpu6050_handle_t mpu_h = {
        .gyro_fs = MPU_GYRO_FS_500,
        .accel_fs = MPU_ACCEL_FS_2
    };
    mpu_init(&mpu_h);

    LOG_I("system initialized.");
    float ax =0, ay, az, gx, gy, gz, temp;
    rt_tick_t last_tick = rt_tick_get(); // 获取当前系统滴答数
    const rt_tick_t period = rt_tick_from_millisecond(20); // 设置 20ms (50Hz) 的周期
    int16_t encoder_count = 0;
    float angle;
    while (1)
    {
        angle = encoder_count % 80 / 80.0f * 360.0f ;
        servo_set_angle(angle);
        oled_write_str_at(1,1,"Count:");
        oled_write_int(encoder_count = encoder_read(),8);
        oled_write_str_at(2,1,"angle:");
        oled_write_float(angle,8);
         rt_thread_mdelay(100);
    }
    return RT_EOK;
}
