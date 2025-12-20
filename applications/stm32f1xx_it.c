#include "stm32f1xx_hal.h"
#include <rtthread.h>
#include "peripheral_init.h"



void I2C1_EV_IRQHandler(void)
{
    rt_interrupt_enter();
    HAL_I2C_EV_IRQHandler(&my_hi2c1.hi2c);
    rt_interrupt_leave();
}

void I2C1_ER_IRQHandler(void)
{
    rt_interrupt_enter();
    HAL_I2C_ER_IRQHandler(&my_hi2c1.hi2c);
    rt_interrupt_leave();
}