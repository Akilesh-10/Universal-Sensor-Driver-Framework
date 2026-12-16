#ifndef MPU6050_H
#define MPU6050_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"
#include "device_template.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MPU6050_I2C_ADDRESS_AD0_LOW  (0x68 << 1)
#define MPU6050_I2C_ADDRESS_AD0_HIGH (0x69 << 1)

#define MPU6050_REG_SMPRT_DIV        0x19
#define MPU6050_REG_CONFIG           0x1A
#define MPU6050_REG_GYRO_CONFIG      0x1B
#define MPU6050_REG_ACCEL_CONFIG     0x1C
#define MPU6050_REG_ACCEL_CONFIG2    0x1D
#define MPU6050_REG_PWR_MGMT_1       0x6B
#define MPU6050_REG_PWR_MGMT_2       0x6C
#define MPU6050_REG_WHO_AM_I         0x75

#define MPU6050_REG_ACCEL_XOUT_H     0x3B
#define MPU6050_REG_ACCEL_XOUT_L     0x3C
#define MPU6050_REG_ACCEL_YOUT_H     0x3D
#define MPU6050_REG_ACCEL_YOUT_L     0x3E
#define MPU6050_REG_ACCEL_ZOUT_H     0x3F
#define MPU6050_REG_ACCEL_ZOUT_L     0x40
#define MPU6050_REG_TEMP_OUT_H       0x41
#define MPU6050_REG_TEMP_OUT_L       0x42
#define MPU6050_REG_GYRO_XOUT_H      0x43
#define MPU6050_REG_GYRO_XOUT_L      0x44
#define MPU6050_REG_GYRO_YOUT_H      0x45
#define MPU6050_REG_GYRO_YOUT_L      0x46
#define MPU6050_REG_GYRO_ZOUT_H      0x47
#define MPU6050_REG_GYRO_ZOUT_L      0x48

#define MPU6050_CHIP_ID              0x68

typedef enum {
    MPU6050_OK = 0,
    MPU6050_ERROR_NOT_INITIALIZED,
    MPU6050_ERROR_COMM_FAILED,
    MPU6050_ERROR_INVALID_PARAM,
    MPU6050_ERROR_INVALID_CHIP_ID,
    MPU6050_ERROR_TIMEOUT
} mpu6050_result_t;

typedef enum {
    MPU6050_GYRO_FS_250 = 0,
    MPU6050_GYRO_FS_500,
    MPU6050_GYRO_FS_1000,
    MPU6050_GYRO_FS_2000
} mpu6050_gyro_fs_t;

typedef enum {
    MPU6050_ACCEL_FS_2 = 0,
    MPU6050_ACCEL_FS_4,
    MPU6050_ACCEL_FS_8,
    MPU6050_ACCEL_FS_16
} mpu6050_accel_fs_t;

typedef struct {
    mpu6050_gyro_fs_t gyro_fs;
    mpu6050_accel_fs_t accel_fs;
    uint8_t sample_rate_div;
    uint32_t timeout_ms;
} mpu6050_config_t;

typedef struct {
    int16_t accel_x_raw;
    int16_t accel_y_raw;
    int16_t accel_z_raw;
    int16_t gyro_x_raw;
    int16_t gyro_y_raw;
    int16_t gyro_z_raw;
    int16_t temp_raw;
} mpu6050_raw_data_t;

typedef struct {
    float accel_x_g;
    float accel_y_g;
    float accel_z_g;
    float gyro_x_dps;
    float gyro_y_dps;
    float gyro_z_dps;
    float temperature;
    uint32_t timestamp_ms;
} mpu6050_data_t;

typedef struct {
    bus_interface_t *bus;
    mpu6050_config_t config;
    uint8_t device_addr;
    bool initialized;
    uint32_t last_read_time;
} mpu6050_t;

mpu6050_result_t mpu6050_init(mpu6050_t *mpu, bus_interface_t *bus, uint8_t device_addr);
mpu6050_result_t mpu6050_deinit(mpu6050_t *mpu);
mpu6050_result_t mpu6050_check_id(mpu6050_t *mpu);
mpu6050_result_t mpu6050_reset(mpu6050_t *mpu);
mpu6050_result_t mpu6050_set_config(mpu6050_t *mpu, const mpu6050_config_t *config);
mpu6050_result_t mpu6050_read_raw(mpu6050_t *mpu, mpu6050_raw_data_t *raw_data);
mpu6050_result_t mpu6050_read_data(mpu6050_t *mpu, mpu6050_data_t *data);
mpu6050_result_t mpu6050_read_accel(mpu6050_t *mpu, float *accel);
mpu6050_result_t mpu6050_read_gyro(mpu6050_t *mpu, float *gyro);
mpu6050_result_t mpu6050_read_temp(mpu6050_t *mpu, float *temp);
void mpu6050_get_default_config(mpu6050_config_t *config);

#ifdef __cplusplus
}
#endif

#endif
