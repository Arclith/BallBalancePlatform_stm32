#include "rtthread.h"
#include "stm32f1xx_hal.h"
#include "shared_drive_init.h"
#include "drv_uart.h"

#define DBG_TAG "comm_thread"
#define DBG_LVL DBG_INFO
#include "rtdbg.h"


#define ACK_RETRY_MS    5 //ack等待重发时间

static rt_thread_t communicate_thread = RT_NULL;
static rt_mailbox_t mb_to_servo = RT_NULL;

uint8_t crc8(const uint8_t *data, uint16_t len)
{
    uint8_t crc = 0xFF;
    for (uint16_t i = 0; i < len; i++) {
        uint8_t b = data[i];   
        crc ^= b;
        for (uint8_t j = 0; j < 8; j++) {
            crc = (crc & 0x80) ? ((uint8_t)((crc << 1) ^ 0x31)) : ((uint8_t)(crc << 1));
        }
        LOG_I("step %d:%02X",i,crc);
    }
    return crc;
}

void send_ack(void){
    uart_send_byte(&my_huart3, 0x7F);
}

uint8_t wait_ack(uint16_t timeout_ms){
    uint8_t buf;
    if(uart_receive(&my_huart3, &buf, 1, timeout_ms) == RT_EOK){
        if(buf == 0x7F){
            return RT_EOK;
        }else{
            return RT_ERROR;
        }
    }else{
        LOG_D("wait_ack timeout");
        return RT_ETIMEOUT;
    }
}

void send_to_esp(const uint8_t* data_buf, uint16_t len,uint16_t timeout_ms){
    if(len > 27){
        LOG_E("send_buf not enough");
        return;
    }
    uint8_t send_buf[32] = {0xAA,0XBB};
    uint8_t i = 0;
    uint8_t rtery_count = timeout_ms/ACK_RETRY_MS;
    rt_memcpy(&send_buf[2], data_buf, len);
    send_buf[len + 2] = 0xCC;
    send_buf[len + 3] = crc8(data_buf, len);
    do{
        uart_send_buf(&my_huart3, send_buf, len + 3);
        i++;
        if(i > rtery_count){
            LOG_E("send_to_esp timeout");
            return;
        }
    }while(wait_ack(ACK_RETRY_MS) != RT_EOK);
}
 
uint8_t listen_to_esp(uint8_t* data_buf, uint16_t len){
    uint8_t recv_buf[32];
    LOG_I("listening to esp...");
    uart_receive( &my_huart3, recv_buf, 2, RT_WAITING_FOREVER);
    if(recv_buf[0] != 0xAA || recv_buf[1] != 0xBB){
        LOG_I("frame head error");
        return RT_ERROR;
    }
    LOG_D("frame head ok");
    volatile uint8_t i = 2;
    do{
        uart_receive(&my_huart3, &recv_buf[i], 1, RT_WAITING_FOREVER);
        i++;
        if(i > len + 3){
            LOG_I("frame tail not find or buf not enough");
            return RT_ERROR;
        }
    }while(recv_buf[i - 1] != 0xCC);
    LOG_D("frame tail ok");
    uart_receive(&my_huart3, &recv_buf[i], 1, RT_WAITING_FOREVER);
    uint8_t crc = crc8(&recv_buf[2], i - 3);
    if(recv_buf[i] != crc){
        LOG_D("crc error,ect:%02X,calc:%02X",recv_buf[i],crc);
        return RT_ERROR;
    }
    LOG_D("crc ok");
    send_ack();
    rt_memcpy(data_buf, &recv_buf[2], i - 3);
    return RT_EOK;
}


void communicate_thread_entry(void *parameter){
    uart_init(&my_huart3);
    mb_to_servo = rt_mb_create("mb_to_servo", 5, RT_IPC_FLAG_FIFO);
    while(1){

#ifdef IDLE_CNT_TEST_ENABLE
        rt_thread_delay(10000);
#endif  

        uint8_t recv_buf[32] = {0};
        if(listen_to_esp(recv_buf, 32) == RT_EOK){
            LOG_I("recv from esp: %s",recv_buf); 
        }
    }

}

int communicate_thread_init(){
    communicate_thread = rt_thread_create("comm_thread",
                                   communicate_thread_entry,
                                   RT_NULL,
                                   512,
                                   6,
                                   10);

    rt_thread_startup(communicate_thread);
    return 0;
}
INIT_APP_EXPORT(communicate_thread_init);