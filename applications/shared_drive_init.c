#include <stm32f1xx_hal.h>
#include "shared_drive_init.h"
#include "ring_buff.h"
#include "stm32f1xx_hal_spi.h"
#include "rtthread.h"

#define DBG_TAG "device_init"
#define DBG_LVL DBG_INFO
#include <rtdbg.h>


my_hi2c_handle_t my_hi2c1 = {
    .base = {
        .count = 0,
        .port = 1, //  I2C1
        .IT = 1,
        .DMA = 1,
    },
    .hi2c = {0},
    .i2c_sem = RT_NULL,
    .hdma_tx = {0},
    .hdma_rx = {0},
};

my_hspi_handle_t my_hspi2 = {
    .base = {
        .count = 0,
        .port = 2, 
        .IT = 1,
        .DMA = 1,
    },
    .hspi = {0},
    .hdma_tx = {0},
    .hdma_rx = {0},
};

rb_t rb_i2c1;
rb_t rb_spi2;

uint8_t i2c1_buf[RB_I2C1_SIZE];
uint8_t spi2_buf[RB_SPI2_SIZE];

void rb_i2c1_handler(rb_t *rb){
    if(rb->read == rb->write){
        rt_sem_release(my_hi2c1.i2c_sem);
        rb->isfree=1;
        return;
    }else{
        rb->isfree=0;
        frame_head_t frame_head;
        static uint8_t temp_buf[I2C1_READ_TEMP_SIZE];
        int8_t ret =rb_read(rb, temp_buf, I2C1_READ_TEMP_SIZE, &frame_head);
        LOG_D("Len:%d read:%d write:%d\n",frame_head.data_len,rb->read,rb->write);
        if(ret < 0){
            LOG_E("RB_i2c Read Error! FrameLen:%d, BufSize:%d", 
                        frame_head.data_len, I2C1_READ_TEMP_SIZE);
             return;
        }
        if(frame_head.device == oled){
            if(frame_head.mode == IT){
                while(HAL_I2C_Master_Transmit_IT(&my_hi2c1.hi2c, 0x78, temp_buf, frame_head.data_len) != HAL_OK){
                    LOG_D("OLED IT transmit error");
                }
            }
            if(frame_head.mode == DMA) {
                while(HAL_I2C_Master_Transmit_DMA(&my_hi2c1.hi2c, 0x78, temp_buf, frame_head.data_len) != HAL_OK){
                    LOG_D("OLED DMA transmit error");
                }
            }
        }
        else if(frame_head.device == mpu){
            if(frame_head.mode == IT) {
                while(HAL_I2C_Master_Transmit_IT(&my_hi2c1.hi2c, 0x68<<1, temp_buf, frame_head.data_len) != HAL_OK){
                    LOG_D("MPU IT transmit error");
                }
            }
            if(frame_head.mode == DMA) {
                while(HAL_I2C_Master_Transmit_DMA(&my_hi2c1.hi2c, 0x68<<1, temp_buf, frame_head.data_len) != HAL_OK){
                    LOG_D("MPU DMA transmit error");
                }
            }
        }
    
    }
}

void i2c_init(my_hi2c_handle_t *my_hi2c){
    
    //引用计数为零,初始化外设
    if(my_hi2c->base.count == 0){

        //初始化i2c1
        if(my_hi2c->base.port == 1){

            rb_init(&rb_i2c1,i2c1_buf,RB_I2C1_SIZE,rb_i2c1_handler);
            my_hi2c->i2c_sem = rt_sem_create("i2c1_mutex",1,RT_IPC_FLAG_FIFO);

            my_hi2c->hi2c.Instance = I2C1;
            my_hi2c->hi2c.Init.ClockSpeed = 400000;                
            my_hi2c->hi2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
            my_hi2c->hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
            if (HAL_I2C_Init(&my_hi2c->hi2c) != HAL_OK){
                LOG_E("I2C1 init error");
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
                /* Enable and set DMA TX IRQ (required for HAL DMA completion callbacks) */
                HAL_NVIC_SetPriority(DMA1_Channel6_IRQn, 5, 0);
                HAL_NVIC_EnableIRQ(DMA1_Channel6_IRQn);
                /* 将 DMA 句柄与 I2C 句柄关联 */
                __HAL_LINKDMA(&my_hi2c->hi2c, hdmatx, my_hi2c->hdma_tx);

                /* 配置 I2C1_RX 对应的 DMA 通道 (DMA1 Channel 7) */
                my_hi2c->hdma_rx.Instance = DMA1_Channel7;
                my_hi2c->hdma_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;      // 传输方向：外设 -> 内存
                my_hi2c->hdma_rx.Init.PeriphInc = DMA_PINC_DISABLE;         // 外设地址不增（固定为 I2C DR 寄存器）
                my_hi2c->hdma_rx.Init.MemInc = DMA_MINC_ENABLE;             // 内存地址自增（写入数组）
                my_hi2c->hdma_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE; // 外设数据宽度：8位
                my_hi2c->hdma_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;    // 内存数据宽度：8位
                my_hi2c->hdma_rx.Init.Mode = DMA_NORMAL;                    // 普通模式（收完一次即停止）
                my_hi2c->hdma_rx.Init.Priority = DMA_PRIORITY_LOW;          // 优先级：低
                HAL_DMA_Init(&my_hi2c->hdma_rx);

                /* Enable and set DMA RX IRQ as well */
                HAL_NVIC_SetPriority(DMA1_Channel7_IRQn, 5, 0);
                HAL_NVIC_EnableIRQ(DMA1_Channel7_IRQn);

                /* 将 DMA RX 句柄与 I2C 句柄关联 */
                __HAL_LINKDMA(&my_hi2c->hi2c, hdmarx, my_hi2c->hdma_rx);

            }

        //初始化i2c2
        }else{
            my_hi2c->hi2c.Instance = I2C2;
            my_hi2c->hi2c.Init.ClockSpeed = 100000;                
            my_hi2c->hi2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
            my_hi2c->hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
            if (HAL_I2C_Init(&my_hi2c->hi2c) != HAL_OK){
                LOG_E("I2C2 init error");
                return;
            }
        }
    }
    my_hi2c->base.count++;
}


//处理I2C传输完成回调
void HAL_I2C_MasterTxCpltCallback(I2C_HandleTypeDef *hi2c){
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_12);
    rb_ITcallback(&rb_i2c1);
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_12);
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
{

    LOG_E("I2C Error: 0x%lx", hi2c-> ErrorCode);

}

void rb_spi2_handler(rb_t *rb){
    if(rb->read == rb->write){
        rb->isfree=1;
        return;
    }else{
        rb->isfree=0;
        frame_head_t frame_head;
        static uint8_t temp_buf[SPI2_READ_TEMP_SIZE];
        int8_t ret =rb_read(rb, temp_buf, SPI2_READ_TEMP_SIZE, &frame_head);
      //  rt_kprintf("Len:%d read:%d write:%d\n",frame_head.data_len,rb->read,rb->write);
        if(ret < 0){
            LOG_E("RB_spi Read Error! FrameLen:%d, BufSize:%d", 
                        frame_head.data_len, SPI2_READ_TEMP_SIZE);
             return;
        }
        if(frame_head.device == w25q){
            if(frame_head.mode == IT){
                while(HAL_SPI_Transmit_IT(&my_hspi2.hspi, temp_buf, frame_head.data_len) != HAL_OK){
                    LOG_D("w25q IT transmit error");
                }
            }
            if(frame_head.mode == DMA) {
                while(HAL_SPI_Transmit_DMA(&my_hspi2.hspi, temp_buf, frame_head.data_len) != HAL_OK){
                    LOG_D("w25q DMA transmit error");
                }
            }
        }
    
    }
}



void spi_init(my_hspi_handle_t *my_hspi){
    if(my_hspi->base.count == 0){

        //初始化spi2
        if(my_hspi->base.port == 2){

            rb_init(&rb_spi2,spi2_buf,RB_SPI2_SIZE,rb_spi2_handler);

            my_hspi->hspi.Instance = SPI2;  // SPI2
            my_hspi->hspi.Init.Mode = SPI_MODE_MASTER;//主模式
            my_hspi->hspi.Init.Direction = SPI_DIRECTION_2LINES;//全双工
            my_hspi->hspi.Init.DataSize = SPI_DATASIZE_8BIT;//8位数据帧
            my_hspi->hspi.Init.CLKPolarity = SPI_POLARITY_LOW;//时钟空闲低电平
            my_hspi->hspi.Init.CLKPhase = SPI_PHASE_1EDGE;//数据捕获于第1个时钟沿
            my_hspi->hspi.Init.NSS = SPI_NSS_SOFT;//软件管理NSS信号
            my_hspi->hspi.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;//波特率预分频16
            my_hspi->hspi.Init.FirstBit = SPI_FIRSTBIT_MSB;//高位先传输
            my_hspi->hspi.Init.CRCPolynomial = 10;//
            if (HAL_SPI_Init(&my_hspi->hspi) != HAL_OK){
                LOG_E("SPI2 init error");
                return;
            }
        }
    }else{
        my_hspi->base.count++;
    }
}
