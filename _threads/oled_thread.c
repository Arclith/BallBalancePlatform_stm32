#include "stm32f1xx_hal.h"
#include <rtthread.h>
#include "oled.h"
#include "keypad.h"
#include <stdbool.h>

static rt_thread_t oled_thread = RT_NULL;
extern float p;
extern float i;
extern float d;
extern bool test_mode;
extern rt_sem_t keypad_sem;

extern struct rt_mailbox mb_to_oled;
uint8_t oled_state = menu;
static rt_tick_t idle_tick = 0;
static uint32_t tick = 0;

float cpu_load = 0.0f;

void cpu_load_cal(void){
    if(tick - rt_tick_get()) idle_tick++;
    tick = rt_tick_get();
    uint8_t derta_tick = tick % 1000;
    static uint8_t i = 1;
    cpu_load = 100.0f - ((idle_tick * 100.0f) / derta_tick);
    if(tick >= 1000 * i){
        idle_tick = 0;
        i++;
    }
}

static void oled_thread_entry(void *parameter)
{
    oled_init();
    uint8_t const_flag = 0;
    rt_ubase_t msg;
    rt_thread_idle_sethook(cpu_load_cal);
    uint8_t x = 3, y = 4; 

    while (1)
    {
        //接收按键消息
        if(rt_mb_recv(&mb_to_oled,&msg,0) == RT_EOK){
            switch (msg){
                case KEY_PGUP: if(oled_state == PAGE_COUNT) break;
                oled_state++; const_flag = 0; oled_clear();rt_sem_release(keypad_sem); break;
                case KEY_PGDN: if(oled_state == 0) break;
                oled_state--; const_flag = 0; oled_clear();rt_sem_release(keypad_sem); break;
            }
            if(oled_state == debug){
                switch (msg){
                    case KEY_RIGHT: oled_clear_word(x,y); y++; oled_write_tri(x,y); break;
                    case KEY_LEFT: oled_clear_word(x,y); y--; oled_write_tri(x,y); break;
                    case KEY_UP: oled_clear_word(x,y); x -= 2; oled_write_tri(x,y); break;
                    case KEY_DOWN: oled_clear_word(x,y); x += 2; oled_write_tri(x,y);break;

                }
            }

        }


        switch (oled_state){
            case debug:
                if(const_flag == 0){
                    oled_write_str_at(1,9,"debug");
                    oled_write_str_at(2,1,"p:");
                    oled_write_str_at(4,1,"i:");
                    oled_write_str_at(6,1,"d:");
                    oled_write_tri(x,y);
                    const_flag = 1;
                }
                oled_write_float_at(2,4,p,8);
                oled_write_float_at(4,4,i,8);
                oled_write_float_at(6,4,d,8);
                break;
            case menu:
                if(const_flag == 0){
                    oled_write_str_at(1,9,"menu");
                    oled_write_str_at(2,1,"encoder:");
                    oled_write_str_at(4,1,"CPU_load:");
                    oled_write_str_at(4,14,"%");
                    oled_write_str_at(6,1,"servo_test:");
                    const_flag = 1;
                }
                oled_write_int_at(2,10,encoder_read(),6);
                uint32_t system_tick = rt_tick_get();
                oled_write_float_at(4,10,cpu_load,4);
                oled_write_int_at(6,13,test_mode ? 1 : 0,1);
        }
    rt_thread_delay(100);
    }
}

int oled_thread_init(void)
{
    oled_thread = rt_thread_create("oled_thread",
                                   oled_thread_entry,
                                   RT_NULL,
                                   1024,
                                   20,
                                   10);

    rt_thread_startup(oled_thread);
    return 0;
}
INIT_APP_EXPORT(oled_thread_init); 


