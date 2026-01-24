#include "stm32f1xx_hal.h"
#include <rtthread.h>
#include "servo.h"
#include "keypad.h"
#include "mylib.h"
#include "encoder.h"
#include "oled.h"
#include <stdbool.h>


float p = 0;
float i = 0;
float d = 0;

extern rt_sem_t keypad_sem;

static rt_thread_t servo_thread = RT_NULL;

uint8_t count = 0, byte = 0;

void pid_debug(bool t){
    static int16_t last_encoder = 0;
    if(!t){
        last_encoder = encoder_read();
        return;
    }
        float *obj = NULL;
        char buf[8];
        switch(count){
            case 0:obj = &p;break;
            case 1:obj = &i;break;
            case 2:obj = &d;break;
        }
        ftoa(*obj,buf,7);
        uint8_t digit = GET_INT_DIGITS(*obj);       
        int16_t derta_encoder = encoder_read() - last_encoder;
        last_encoder = encoder_read();
        if(derta_encoder != 0){
            if(derta_encoder < 0 && buf[0] == '0' && byte == 0) return; 
            if(byte < digit) *obj += (float)derta_encoder * power(10, digit - byte - 1);
            if(byte == digit) return;
            if(byte > digit) *obj += (float)derta_encoder / power(10, byte - digit);
        }
}

void servo_test(bool t){
    if(!t) return;
    float angle;
    angle = encoder_read() % 20 / 20.0f * 360.0f ;
    servo_set_angle(angle);

}

bool test_mode = false, debug_mode = true;

void servo_thread_entry(void *_parameter){
    rt_base_t msg;
    extern struct rt_mailbox mb_to_servo;
    servo_init();
    encoder_init();
    while (1)
    {

#ifdef IDLE_CNT_TEST_ENABLE
        rt_thread_delay(10000);
#endif
           //接收按键消息
        if(rt_mb_recv(&mb_to_servo,&msg,0) == RT_EOK){
            rt_sem_take(keypad_sem,1000);
            if(oled_state == debug) {
                test_mode = false;
                debug_mode = true;
                switch (msg){
                    case KEY_UP:
                        count = count == 0 ? 0 : count - 1;
                        break;
                    case KEY_DOWN:
                        count = count == 2 ? 2 : count + 1;
                        break;
                    case KEY_RIGHT:
                        byte++;
                        break;
                    case KEY_LEFT:
                        byte--;
                        break;
                    case KEY_OK:
                        rt_kprintf("P:%.4f I:%.4f D:%.4f\n",p,i,d);
                }
            }
            if(oled_state == menu){
                debug_mode = false;
                switch (msg){
                    case KEY_OK:
                        test_mode = true;
                        break;
                    case KEY_BACK:
                        test_mode = false;
                        break;
                }
            }
            rt_sem_release(keypad_sem);
        }
        pid_debug(debug_mode);
        servo_test(test_mode);
        rt_thread_mdelay(10);
    }
}

int servo_thread_init(){
    servo_thread = rt_thread_create("servo_thread",
                                servo_thread_entry,
                                   RT_NULL,
                                   512,
                                   25,
                                   10);

    rt_thread_startup(servo_thread);
}
INIT_APP_EXPORT(servo_thread_init);

