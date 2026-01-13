#include <stm32f1xx_hal.h>
#include <rtthread.h>

TIM_HandleTypeDef htim4;

/**
 * @brief 初始化 TIM4 为 PWM 模式 (用于控制舵机)
 * @param period 周期 (单位通常为脉冲数，对应 20ms)
 * @param pulse 初始占空比 (500~2500 对应 0.5ms~2.5ms)
 */
void servo_init(void)
{
    TIM_OC_InitTypeDef sConfigOC = {0};

    // 1. 开启时钟
    __HAL_RCC_TIM4_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    // 2. 配置引脚 (PB9 -> TIM4_CH4)
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 3. 配置定时器基础参数 (产生 50Hz 信号)
    // 频率 = 72MHz / (prescaler + 1) / (period + 1)
    // 50Hz = 72,000,000 / 72 / 20,000
    htim4.Instance = TIM4;
    htim4.Init.Prescaler = 72 - 1;             // 72分频，计数频率 1MHz (1us一次)
    htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim4.Init.Period = 20000 - 1;             // 自动重装载值，20ms 周期
    htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_PWM_Init(&htim4);

    // 4. 配置 PWM 通道
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 1500;                // 初始位置: 90度 (1.5ms)
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_4);

    // 5. 启动 PWM
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);
}

/**
 * @brief 设置舵机角度
 * @param angle -90 ~ 90 度
 */
void servo_set_angle(float angle)
{
    angle += 90.0f;
    if (angle < 0.0f) angle = 0.0f;
    if (angle > 180.0f) angle = 180.0f;
    uint32_t pulse = (uint32_t)(500 + (angle / 180.0f) * 2000);
    __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_4, pulse);
}

void servo_off(void)
{
    HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_4);
}

void servo_on(void)
{
    HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_4);
}