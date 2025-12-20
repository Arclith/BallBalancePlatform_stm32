#include "serial.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_usart.h"
#include <stdint.h>
#include <string.h>
#include <stm32f1xx_hal_rcc.h>

  USART_HandleTypeDef huart1;

void USART1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /*  开时钟 */
    __HAL_RCC_GPIOA_CLK_ENABLE();     // GPIOA 时钟
    __HAL_RCC_USART1_CLK_ENABLE();    // USART2 时钟

    /*  配置 TX (PA9) 和 RX (PA10) 引脚为复用功能 */
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;         // 复用推挽
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;         
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /*  配置 USART 参数 */
    huart1.Instance = USART1;       //句柄
    huart1.Init.BaudRate = 115200;      //波特率
    huart1.Init.WordLength = USART_WORDLENGTH_8B;       //数据包长度8位
    huart1.Init.StopBits = USART_STOPBITS_1;        //停止位1位
    huart1.Init.Parity = USART_PARITY_NONE;         //无校验
    huart1.Init.Mode = USART_MODE_TX_RX;            //双向通信
    HAL_USART_Init(&huart1);
}

void USART1_TranStr(uint8_t* str){
    HAL_USART_Transmit(&huart1, str, strlen((char*)str), 1000);
}

void USART1_ReceiveStr(uint8_t *str){
    HAL_USART_Receive(&huart1,  str, strlen((char*)str), 1000);
}
 
