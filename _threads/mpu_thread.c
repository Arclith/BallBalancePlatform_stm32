#include "stm32f1xx_hal.h"
#include <rtthread.h>
#include "mpu6050.h"
#include "shared_drive_init.h"
#include "serial.h"

extern my_hi2c_handle_t my_hi2c1;
mpu6050_handle_t mpu_handle = {
    .gyro_fs = MPU_GYRO_FS_500,
    .accel_fs = MPU_ACCEL_FS_2,
    .i2c = &my_hi2c1,
};

static rt_thread_t mpu_thread = RT_NULL;

void data_analyze(float f){
    /*
     * 在此处实现完整的发送帧格式：
     * [0xAA,0xBB,0xCC] + 4 字节 float(little-endian) + checksum
     * checksum = sum(data_bytes) & 0xFF
     * 注意：我们使用 uart1_send_bytes/uart1_send_float 提供的底层发送接口
     */
    uint8_t header[3] = {0xAA, 0xBB, 0xCC};
    uint8_t fbuf[4];
    rt_memcpy(fbuf, &f, 4); /* 小端平台：内存拷贝即为 little-endian 序列 */

    uint8_t sum = 0;
    for (int i = 0; i < 4; i++) sum += fbuf[i];

    /* 先发送头，再发送 float 原始字节，最后发送校验 */
    uart1_send_bytes(header, 3);
    uart1_send_bytes(fbuf, 4);
    uart1_send_bytes(&sum, 1);
}

void mpu_thread_entry(void *parameter)
{   float ax, ay, az, gx, gy, gz, temp;
    mpu_init(&mpu_handle);
    hal_uart1_link();
    while (1)
    {
        mpu_read(&mpu_handle, &ax, &ay, &az, &gx, &gy, &gz, &temp);
        rt_thread_delay(10);
    }
}

int mpu_thread_init(){
    mpu_thread = rt_thread_create("mpu_thread",
                                   mpu_thread_entry,
                                   RT_NULL,
                                   512,
                                   15,
                                   10);

    rt_thread_startup(mpu_thread);
    return 0;
}
INIT_APP_EXPORT(mpu_thread_init);