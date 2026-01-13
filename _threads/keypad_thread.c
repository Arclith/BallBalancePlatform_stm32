#include "stm32f1xx_hal.h"
#include <rtthread.h>
#include "keypad.h"

static rt_thread_t keypad_thread = RT_NULL;
static rt_mailbox_t keypad_mb = RT_NULL;

static void keypad_thread_entry(void *parameter){
    keypad_t keypad = {
        .pin_row = {GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_2, GPIO_PIN_3}, 
        .pin_col = {GPIO_PIN_4, GPIO_PIN_5, GPIO_PIN_6, GPIO_PIN_7}, 
        .GPIOx = GPIOA 
    };
    register_key_callback();
    keypad_init(&keypad);
    while (1)
    {
        keypad_update(&keypad);
        rt_thread_mdelay(20); 
    }
}

int keypad_thread_init(){
    keypad_thread = rt_thread_create("keypad_thread",
                                   keypad_thread_entry,
                                   RT_NULL,
                                   512,
                                   15,
                                   10);

    rt_thread_startup(keypad_thread);
    return 0;
}
INIT_APP_EXPORT(keypad_thread_init);

//按键功能函数
void key_callback1(uint8_t key_val){
    //发送邮箱给oled线程

}

//注册按键功能
void register_key_callback(){
    key_callback[1] = key_callback1;
    
}