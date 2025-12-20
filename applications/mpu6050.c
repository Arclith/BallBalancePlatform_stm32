#include <stm32f1xx_hal.h>
#include "ring_buff.h"

/* 
 I2C_HandleTypeDef hi2c1={0};
void mpu_send_command(uint8_t command);



rb_t rb_mpu;
uint8_t mpu_buf[RB_MPU_SIZE];

void rb_oled_handler(rb_t *rb){
    if(rb->read == rb->write){
        rb->isfree=1;
        return;
    }else{
        rb->isfree=0;
        uint8_t len;
        static uint8_t temp_buf[MPU_READ_BUFF_SIZE];
        len = rb_read(rb,temp_buf,MPU_READ_BUFF_SIZE);
        if(len == 0){
            rt_kprintf("oled rb read error\n");
            return;
        }
        HAL_I2C_Master_Transmit_IT(&hi2c1, 0x78, temp_buf, len);
    }
}

void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c){
    rb_ITcallback(&rb_oled);
}




void mpu6050_init(void)
*/