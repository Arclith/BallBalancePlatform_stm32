#ifndef PERIPHERAL_INIT_H
#define PERIPHERAL_INIT_H

#include "stm32f1xx_hal.h"  // 必要 HAL 头
#include <stdint.h>
#include "ring_buff.h"
#include "rtthread.h"

#ifdef __cplusplus
extern "C" {
#endif



//基类
typedef struct {
    uint8_t count:4;// 引用计数
    uint8_t port:2;//外设号
    uint8_t IT:1; //是否使用中断
    uint8_t DMA:1;//是否使用DMA
} drive_base_t;


//i2c
#define RB_I2C1_SIZE 1500
#define I2C1_READ_TEMP_SIZE 1025

typedef struct my_hi2c {
    drive_base_t base;
    I2C_HandleTypeDef hi2c;
    rt_sem_t i2c_sem;
    DMA_HandleTypeDef hdma_tx;
    DMA_HandleTypeDef hdma_rx;
}my_hi2c_handle_t;

 enum {
    oled = 0,
    mpu = 1
};

extern my_hi2c_handle_t my_hi2c1;
extern rb_t rb_i2c1;
extern uint8_t i2c1_buf[RB_I2C1_SIZE];
extern rt_mutex_t i2c1_mutex;

void i2c_init(my_hi2c_handle_t *hi2c);


//spi
typedef struct my_hspi {
    drive_base_t base;
    SPI_HandleTypeDef hspi;
    DMA_HandleTypeDef hdma_tx;
    DMA_HandleTypeDef hdma_rx;
}my_hspi_handle_t;

#define RB_SPI2_SIZE 1500
#define SPI2_READ_TEMP_SIZE 129

extern my_hspi_handle_t my_hspi2;
extern rb_t rb_spi2;    
extern uint8_t spi2_buf[RB_SPI2_SIZE];

void spi_init(my_hspi_handle_t *hspi);

enum{
    w25q = 0,

};
#ifdef __cplusplus
}
#endif

#endif /* PERIPHERAL_INIT_H */