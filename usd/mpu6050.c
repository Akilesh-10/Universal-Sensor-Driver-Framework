#include "mpu6050.h"
#include <string.h>
#include "systick.h"

static uint16_t mpu6050_readRegister(mpu6050_t *mpu, uint8_t reg);
static void mpu6050_writeRegister(mpu6050_t *mpu, uint8_t reg, uint16_t value);
static void mpu6050_readRegs(mpu6050_t *mpu, uint8_t reg, uint8_t *data, uint16_t len);

mpu6050_result_t mpu6050_init(mpu6050_t *mpu, bus_interface_t *bus, uint8_t device_addr)
{
    if (mpu == NULL || bus == NULL) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    mpu->bus = bus;
    mpu->device_addr = device_addr;
    mpu->initialized = false;
    mpu->last_read_time = 0;

    mpu6050_get_default_config(&mpu->config);

    mpu6050_result_t result = mpu6050_check_id(mpu);
    if (result != MPU6050_OK) {
        return result;
    }

    mpu6050_reset(mpu);
    systick_delay_ms(100);

    result = mpu6050_set_config(mpu, &mpu->config);
    if (result != MPU6050_OK) {
        return result;
    }

    mpu->initialized = true;
    mpu->last_read_time = systick_get_ms();

    return MPU6050_OK;
}

mpu6050_result_t mpu6050_deinit(mpu6050_t *mpu)
{
    if (mpu == NULL) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    mpu->initialized = false;
    memset(&mpu->config, 0, sizeof(mpu6050_config_t));

    return MPU6050_OK;
}

mpu6050_result_t mpu6050_check_id(mpu6050_t *mpu)
{
    if (mpu == NULL || mpu->bus == NULL) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    uint8_t id = 0;
    sensor_status_t status = bus_read_register(mpu->bus, MPU6050_REG_WHO_AM_I, &id);

    if (status != SENSOR_STATUS_OK) {
        return MPU6050_ERROR_COMM_FAILED;
    }

    if (id != MPU6050_CHIP_ID) {
        return MPU6050_ERROR_INVALID_CHIP_ID;
    }

    return MPU6050_OK;
}

mpu6050_result_t mpu6050_reset(mpu6050_t *mpu)
{
    if (mpu == NULL || mpu->bus == NULL) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    bus_write_register(mpu->bus, MPU6050_REG_PWR_MGMT_1, 0x80);
    systick_delay_ms(100);

    return MPU6050_OK;
}

mpu6050_result_t mpu6050_set_config(mpu6050_t *mpu, const mpu6050_config_t *config)
{
    if (mpu == NULL || config == NULL) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    uint8_t temp;

    bus_write_register(mpu->bus, MPU6050_REG_SMPRT_DIV, config->sample_rate_div);

    temp = (config->gyro_fs & 0x03) << 3;
    bus_write_register(mpu->bus, MPU6050_REG_GYRO_CONFIG, temp);

    temp = (config->accel_fs & 0x03) << 3;
    bus_write_register(mpu->bus, MPU6050_REG_ACCEL_CONFIG, temp);

    bus_write_register(mpu->bus, MPU6050_REG_PWR_MGMT_1, 0x01);

    mpu->config.gyro_fs = config->gyro_fs;
    mpu->config.accel_fs = config->accel_fs;
    mpu->config.sample_rate_div = config->sample_rate_div;
    mpu->config.timeout_ms = config->timeout_ms;

    return MPU6050_OK;
}

mpu6050_result_t mpu6050_read_raw(mpu6050_t *mpu, mpu6050_raw_data_t *raw_data)
{
    if (mpu == NULL || raw_data == NULL || !mpu->initialized) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    uint8_t raw[14];

    sensor_status_t status = bus_read_registers(
        mpu->bus,
        MPU6050_REG_ACCEL_XOUT_H,
        raw,
        14
    );

    if (status != SENSOR_STATUS_OK) {
        return MPU6050_ERROR_COMM_FAILED;
    }

    raw_data->accel_x_raw = (int16_t)((raw[0] << 8) | raw[1]);
    raw_data->accel_y_raw = (int16_t)((raw[2] << 8) | raw[3]);
    raw_data->accel_z_raw = (int16_t)((raw[4] << 8) | raw[5]);
    raw_data->temp_raw = (int16_t)((raw[6] << 8) | raw[7]);
    raw_data->gyro_x_raw = (int16_t)((raw[8] << 8) | raw[9]);
    raw_data->gyro_y_raw = (int16_t)((raw[10] << 8) | raw[11]);
    raw_data->gyro_z_raw = (int16_t)((raw[12] << 8) | raw[13]);

    mpu->last_read_time = systick_get_ms();

    return MPU6050_OK;
}

mpu6050_result_t mpu6050_read_data(mpu6050_t *mpu, mpu6050_data_t *data)
{
    if (mpu == NULL || data == NULL) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    mpu6050_raw_data_t raw;
    mpu6050_result_t result = mpu6050_read_raw(mpu, &raw);

    if (result != MPU6050_OK) {
        return result;
    }

    float accel_scale;
    switch (mpu->config.accel_fs) {
        case MPU6050_ACCEL_FS_2:
            accel_scale = 16384.0f;
            break;
        case MPU6050_ACCEL_FS_4:
            accel_scale = 8192.0f;
            break;
        case MPU6050_ACCEL_FS_8:
            accel_scale = 4096.0f;
            break;
        case MPU6050_ACCEL_FS_16:
            accel_scale = 2048.0f;
            break;
        default:
            accel_scale = 16384.0f;
            break;
    }

    float gyro_scale;
    switch (mpu->config.gyro_fs) {
        case MPU6050_GYRO_FS_250:
            gyro_scale = 131.0f;
            break;
        case MPU6050_GYRO_FS_500:
            gyro_scale = 65.5f;
            break;
        case MPU6050_GYRO_FS_1000:
            gyro_scale = 32.8f;
            break;
        case MPU6050_GYRO_FS_2000:
            gyro_scale = 16.4f;
            break;
        default:
            gyro_scale = 131.0f;
            break;
    }

    data->accel_x_g = (float)raw.accel_x_raw / accel_scale;
    data->accel_y_g = (float)raw.accel_y_raw / accel_scale;
    data->accel_z_g = (float)raw.accel_z_raw / accel_scale;

    data->gyro_x_dps = (float)raw.gyro_x_raw / gyro_scale;
    data->gyro_y_dps = (float)raw.gyro_y_raw / gyro_scale;
    data->gyro_z_dps = (float)raw.gyro_z_raw / gyro_scale;

    data->temperature = ((float)raw.temp_raw / 340.0f) + 36.53f;
    data->timestamp_ms = mpu->last_read_time;

    return MPU6050_OK;
}

mpu6050_result_t mpu6050_read_accel(mpu6050_t *mpu, float *accel)
{
    if (mpu == NULL || accel == NULL) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    mpu6050_data_t data;
    mpu6050_result_t result = mpu6050_read_data(mpu, &data);

    if (result == MPU6050_OK) {
        accel[0] = data.accel_x_g;
        accel[1] = data.accel_y_g;
        accel[2] = data.accel_z_g;
    }

    return result;
}

mpu6050_result_t mpu6050_read_gyro(mpu6050_t *mpu, float *gyro)
{
    if (mpu == NULL || gyro == NULL) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    mpu6050_data_t data;
    mpu6050_result_t result = mpu6050_read_data(mpu, &data);

    if (result == MPU6050_OK) {
        gyro[0] = data.gyro_x_dps;
        gyro[1] = data.gyro_y_dps;
        gyro[2] = data.gyro_z_dps;
    }

    return result;
}

mpu6050_result_t mpu6050_read_temp(mpu6050_t *mpu, float *temp)
{
    if (mpu == NULL || temp == NULL) {
        return MPU6050_ERROR_INVALID_PARAM;
    }

    mpu6050_data_t data;
    mpu6050_result_t result = mpu6050_read_data(mpu, &data);

    if (result == MPU6050_OK) {
        *temp = data.temperature;
    }

    return result;
}

void mpu6050_get_default_config(mpu6050_config_t *config)
{
    if (config == NULL) {
        return;
    }

    config->gyro_fs = MPU6050_GYRO_FS_250;
    config->accel_fs = MPU6050_ACCEL_FS_2;
    config->sample_rate_div = 0;
    config->timeout_ms = 100;
}

static uint16_t mpu6050_readRegister(mpu6050_t *mpu, uint8_t reg)
{
    uint8_t data[2];
    sensor_status_t status = bus_read_registers(mpu->bus, reg, data, 2);

    if (status != SENSOR_STATUS_OK) {
        return 0;
    }

    return (uint16_t)((data[0] << 8) | data[1]);
}

static void mpu6050_writeRegister(mpu6050_t *mpu, uint8_t reg, uint16_t value)
{
    uint8_t data[2];
    data[0] = (uint8_t)((value >> 8) & 0xFF);
    data[1] = (uint8_t)(value & 0xFF);

    bus_write_registers(mpu->bus, reg, data, 2);
}

static void mpu6050_readRegs(mpu6050_t *mpu, uint8_t reg, uint8_t *data, uint16_t len)
{
    bus_read_registers(mpu->bus, reg, data, len);
}
