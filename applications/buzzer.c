#include "buzzer.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_tim.h"
#include <stdint.h>

/*pwm输出计时器*/
TIM_HandleTypeDef htim3;

/*中断计时器*/
TIM_HandleTypeDef htim2;

buzzer_t buzzer;

/* 初始化蜂鸣器 GPIO 和 TIM3 PWM */
void Buzzer_Init(buzzer_t *buzzer) {

    /* 使能外设时钟 */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();

    /* 定时器基础配置 */
    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 72 - 1;   // 72MHz / 72 = 1MHz (1us计数)
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.Period = 1000000 / buzzer->frequency - 1;  // 根据Hz计算周期（单位us）
    HAL_TIM_PWM_Init(&htim3);

    /* 配置 PWM 通道 */
    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = (htim3.Init.Period + 1) / 2;  // 占空比50%
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_ENABLE;
    HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0);

     /* 初始化 TIM2 定时器用于中断计时 */
    __HAL_RCC_TIM2_CLK_ENABLE();
    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 72000 - 1;     // 72MHz / 72000 = 1kHz，1 tick = 1ms
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 10 - 1;      
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_Base_Init(&htim2);

    // 启用 TIM2 中断
    HAL_NVIC_SetPriority(TIM2_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);
}

/* 启动蜂鸣器 */
void Buzzer_Start(uint16_t frequency) {
    
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = buzzer.GPIO_pin;    
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(buzzer.GPIOx, &GPIO_InitStruct);

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, (1000000 / frequency) / 2); // 50% 占空比
}

/* 停止蜂鸣器 */
void Buzzer_Stop(void) {

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0);
    HAL_GPIO_DeInit(buzzer.GPIOx, buzzer.GPIO_pin);
}

/*蜂鸣器响running_time_ms*/
void Buzzer_Running(uint16_t running_time_ms, uint16_t frequency) {

    // 修改自动重装载值和比较值（控制周期与占空比）
    __HAL_TIM_SET_AUTORELOAD(&htim3, (1000000 / frequency) - 1); // 1MHz时钟
      __HAL_TIM_SET_COUNTER(&htim3, 0);  // 
    HAL_TIM_GenerateEvent(&htim3, TIM_EVENTSOURCE_UPDATE);

    // 开启蜂鸣器
    Buzzer_Start(frequency);

    //开启中断
    __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
    __HAL_TIM_SET_AUTORELOAD(&htim2, running_time_ms - 1);
    __HAL_TIM_SET_COUNTER(&htim2, 0);   
    HAL_TIM_Base_Start_IT(&htim2);   
}


void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&htim2);
}

//中断回调函数关闭蜂鸣器
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2)
    {
        // 时间到，关闭蜂鸣器
        Buzzer_Stop();

        // 停止定时器
        HAL_TIM_Base_Stop_IT(&htim2);
    }
}
