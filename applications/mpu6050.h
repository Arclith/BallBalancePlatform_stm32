#ifndef MPU6050_H
#define MPU6050_H

#include "stm32f1xx_hal.h"  // 必要 HAL 头
#include <stdint.h>
#include "drive_init.h"

#ifdef __cplusplus
extern "C" {
#endif

// 陀螺仪量程 (GYRO_CONFIG 0x1B)
#define MPU_GYRO_FS_250         0x00
#define MPU_GYRO_FS_500         0x08
#define MPU_GYRO_FS_1000        0x10
#define MPU_GYRO_FS_2000        0x18

// 加速度计量程 (ACCEL_CONFIG 0x1C)
#define MPU_ACCEL_FS_2          0x00    
#define MPU_ACCEL_FS_4          0x08
#define MPU_ACCEL_FS_8          0x10
#define MPU_ACCEL_FS_16         0x18


// 数字低通滤波器配置 (CONFIG 0x1A)
#define MPU_DLPF_260HZ          0x00
#define MPU_DLPF_184HZ          0x01
#define MPU_DLPF_94HZ           0x02
#define MPU_DLPF_44HZ           0x03
#define MPU_DLPF_21HZ           0x04
#define MPU_DLPF_10HZ           0x05
#define MPU_DLPF_5HZ            0x06

// MPU6050 句柄
typedef struct {
    uint8_t gyro_fs;         // 陀螺仪量程配置 (如 MPU_GYRO_FS_500)
    uint8_t accel_fs;        // 加速度计量程配置 (如 MPU_ACCEL_FS_2)
    my_hi2c_handle_t *i2c;          // I2C 句柄指针
} mpu6050_handle_t;

void mpu_init(mpu6050_handle_t *handle);
void mpu_set_dlpf(uint8_t dlpf);
void mpu_read(mpu6050_handle_t *handle, float *ax, float *ay, float *az,
                 float *gx, float *gy, float *gz, float *temp);

#ifdef __cplusplus
}
#endif

#endif /* MPU6050_H */
