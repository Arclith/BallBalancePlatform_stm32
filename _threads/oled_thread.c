#include "stm32f1xx_hal.h"
#include <rtthread.h>
#include "oled.h"

static rt_thread_t oled_thread = RT_NULL;

static void oled_thread_entry(void *parameter)
{
    oled_init();
    while (1)
    {
        
    }
}

int oled_thread_init(void)
{
    oled_thread = rt_thread_create("oled_thread",
                                   oled_thread_entry,
                                   RT_NULL,
                                   2048,
                                   20,
                                   10);

    rt_thread_startup(oled_thread);
    return 0;
}
INIT_APP_EXPORT(oled_thread_init); 