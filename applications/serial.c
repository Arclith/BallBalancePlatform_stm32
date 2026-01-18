#include "rtthread.h"
#include "serial.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_uart.h"
#include <stdint.h>
#include <string.h>
#include <stm32f1xx_hal_rcc.h>


  UART_HandleTypeDef huart1;

void UART1_Init(void)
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
    HAL_UART_Init(&huart1);
}

// 2. 关联函数（在 main 函数开头调用一次即可）
void hal_uart1_link(void)
{
    // 指向硬件实例
    huart1.Instance = USART1;
    
    // 关键：手动设置 HAL 句柄状态为 READY
    // 否则直接调用 HAL_UART_Transmit 会因为状态不是 READY 而返回 HAL_BUSY 或 HAL_ERROR
    huart1.gState = HAL_UART_STATE_READY;
    huart1.RxState = HAL_UART_STATE_READY;
}

void uart1_send_str(uint8_t* str){
    HAL_UART_Transmit(&huart1, str, strlen((char*)str), 1000);
}

void uart1_receive_str(uint8_t *str){
    HAL_UART_Receive(&huart1,  str, strlen((char*)str), 1000);
}
 
void uart1_send_bytes(const uint8_t *buf, uint16_t len)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)buf, len, 50);
}

/**
 * @brief 发送 4 字节的 float 数据（仅发送 float 的原始 4 字节，不包含头或校验）
 * @param f 要发送的单精度浮点数（小端字节序）
 *
 * 说明：该函数只发送 float 的 4 字节表示，帧头与校验需由上层组装并发送。
 */
void uart1_send_float(float f){
    uint8_t buf[4];
    rt_memcpy(buf, &f, 4);
    HAL_UART_Transmit(&huart1, buf, 4, 50);
}