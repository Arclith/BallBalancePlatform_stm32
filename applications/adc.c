#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_adc.h"
#include <stdint.h>

ADC_HandleTypeDef hadc1;

void ADC1_Init(void)
{
        __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin  = GPIO_PIN_1;           // PB1
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;     // 模拟模式
    GPIO_InitStruct.Pull = GPIO_NOPULL;          // ADC 输入必须无上下拉
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    ADC_ChannelConfTypeDef sConfig = {0};

    __HAL_RCC_ADC1_CLK_ENABLE();

    hadc1.Instance = ADC1;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.ScanConvMode          = ADC_SCAN_DISABLE;        // 单通道
    hadc1.Init.ContinuousConvMode    = DISABLE;                 // 禁止连续转换
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.NbrOfConversion       = 1;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;      // 软件触发
    HAL_ADC_Init(&hadc1);

    sConfig.Channel      = ADC_CHANNEL_9;        // PB1 的 ADC 通道
    sConfig.Rank         = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
}

uint16_t ADC1_filter(uint16_t val){
    static uint16_t adc[64] = {0};
    static uint16_t adc_i = 0;
    adc[adc_i] = val;
    adc_i = (adc_i + 1)%64;
    uint32_t sum = 0;
    for(uint8_t i = 0;i <= 64;i++){
        sum = sum + adc[i];
    }
    return sum / 64;
}

uint16_t ADC1_read(void) {
    uint16_t val = 0 ;

    // 启动 ADC
    HAL_ADC_Start(&hadc1);

    // 检查 ADC 是否完成转换
    if(HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
        val = HAL_ADC_GetValue(&hadc1); // 读取值
        HAL_ADC_Stop(&hadc1);           // 停止 ADC
    }
    val = ADC1_filter(val);
    return val; // 如果没完成，返回 0 或上一次值
}
