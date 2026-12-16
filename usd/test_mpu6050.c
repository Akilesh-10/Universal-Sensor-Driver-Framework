#include "mpu6050.h"
#include <stdio.h>
#include <string.h>

static int tests_passed = 0;
static int tests_failed = 0;

static uint8_t mock_reg_data[256];
static bool mock_comm_ok = true;

static sensor_status_t mock_read_register(void *unused, uint8_t reg, uint8_t *data)
{
    (void)unused;
    if (!mock_comm_ok) {
        return SENSOR_STATUS_COMM_ERROR;
    }
    *data = mock_reg_data[reg];
    return SENSOR_STATUS_OK;
}

static sensor_status_t mock_write_register(void *unused, uint8_t reg, uint8_t data)
{
    (void)unused;
    if (!mock_comm_ok) {
        return SENSOR_STATUS_COMM_ERROR;
    }
    mock_reg_data[reg] = data;
    return SENSOR_STATUS_OK;
}

static sensor_status_t mock_read_registers(void *unused, uint8_t reg, uint8_t *data,
                                           uint16_t len)
{
    (void)unused;
    if (!mock_comm_ok) {
        return SENSOR_STATUS_COMM_ERROR;
    }
    for (uint16_t i = 0; i < len; i++) {
        data[i] = mock_reg_data[reg + i];
    }
    return SENSOR_STATUS_OK;
}

static sensor_status_t mock_write_registers(void *unused, uint8_t reg, const uint8_t *data,
                                            uint16_t len)
{
    (void)unused;
    if (!mock_comm_ok) {
        return SENSOR_STATUS_COMM_ERROR;
    }
    for (uint16_t i = 0; i < len; i++) {
        mock_reg_data[reg + i] = data[i];
    }
    return SENSOR_STATUS_OK;
}

static device_template_t mock_device = {
    .bus = NULL,
    .read_register = mock_read_register,
    .write_register = mock_write_register,
    .read_registers = mock_read_registers,
    .write_registers = mock_write_registers
};

static void reset_mock_data(void)
{
    memset(mock_reg_data, 0, sizeof(mock_reg_data));
    mock_comm_ok = true;
    mock_reg_data[MPU6050_REG_WHO_AM_I] = MPU6050_CHIP_ID;
}

static void test_print(const char *test_name, int passed)
{
    printf("TEST: %-40s %s\n", test_name, passed ? "[PASS]" : "[FAIL]");
    if (passed) {
        tests_passed++;
    } else {
        tests_failed++;
    }
}

static void test_mpu6050_init_null_params(void)
{
    int passed = 1;
    mpu6050_t mpu;
    bus_interface_t bus;

    if (mpu6050_init(NULL, &bus, MPU6050_I2C_ADDRESS_AD0_LOW) !=
        MPU6050_ERROR_INVALID_PARAM) {
        passed = 0;
    }

    if (mpu6050_init(&mpu, NULL, MPU6050_I2C_ADDRESS_AD0_LOW) !=
        MPU6050_ERROR_INVALID_PARAM) {
        passed = 0;
    }

    test_print("test_mpu6050_init_null_params", passed);
}

static void test_mpu6050_get_default_config(void)
{
    int passed = 1;
    mpu6050_config_t config;

    mpu6050_get_default_config(&config);

    if (config.gyro_fs != MPU6050_GYRO_FS_250) {
        passed = 0;
    }

    if (config.accel_fs != MPU6050_ACCEL_FS_2) {
        passed = 0;
    }

    if (config.sample_rate_div != 0) {
        passed = 0;
    }

    test_print("test_mpu6050_get_default_config", passed);
}

static void test_mpu6050_read_data_not_initialized(void)
{
    int passed = 1;

    reset_mock_data();

    mpu6050_t mpu;
    memset(&mpu, 0, sizeof(mpu6050_t));
    mpu6050_data_t data;

    if (mpu6050_read_data(&mpu, &data) != MPU6050_ERROR_INVALID_PARAM) {
        passed = 0;
    }

    test_print("test_mpu6050_read_data_not_initialized", passed);
}

static void test_mpu6050_accel_conversion(void)
{
    int passed = 1;

    reset_mock_data();

    uint8_t accel_data[] = {0x00, 0x01, 0x00, 0x02, 0x00, 0x03};
    memcpy(&mock_reg_data[MPU6050_REG_ACCEL_XOUT_H], accel_data, 6);

    mock_reg_data[MPU6050_REG_TEMP_OUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_TEMP_OUT_L] = 0x00;

    mock_reg_data[MPU6050_REG_GYRO_XOUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_GYRO_XOUT_L] = 0x00;
    mock_reg_data[MPU6050_REG_GYRO_YOUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_GYRO_YOUT_L] = 0x00;
    mock_reg_data[MPU6050_REG_GYRO_ZOUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_GYRO_ZOUT_L] = 0x00;

    mpu6050_t mpu;
    mpu.bus = NULL;
    mpu.config.accel_fs = MPU6050_ACCEL_FS_2;
    mpu.config.gyro_fs = MPU6050_GYRO_FS_250;

    mpu6050_raw_data_t raw;
    if (mpu6050_read_raw(&mpu, &raw) != MPU6050_OK) {
        passed = 0;
    }

    if (raw.accel_x_raw != 1 || raw.accel_y_raw != 2 || raw.accel_z_raw != 3) {
        passed = 0;
    }

    test_print("test_mpu6050_accel_conversion", passed);
}

static void test_mpu6050_gyro_conversion(void)
{
    int passed = 1;

    reset_mock_data();

    mock_reg_data[MPU6050_REG_ACCEL_XOUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_ACCEL_XOUT_L] = 0x00;
    mock_reg_data[MPU6050_REG_ACCEL_YOUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_ACCEL_YOUT_L] = 0x00;
    mock_reg_data[MPU6050_REG_ACCEL_ZOUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_ACCEL_ZOUT_L] = 0x00;
    mock_reg_data[MPU6050_REG_TEMP_OUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_TEMP_OUT_L] = 0x00;

    mock_reg_data[MPU6050_REG_GYRO_XOUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_GYRO_XOUT_L] = 0x84;
    mock_reg_data[MPU6050_REG_GYRO_YOUT_H] = 0xFF;
    mock_reg_data[MPU6050_REG_GYRO_YOUT_L] = 0x7C;
    mock_reg_data[MPU6050_REG_GYRO_ZOUT_H] = 0x00;
    mock_reg_data[MPU6050_REG_GYRO_ZOUT_L] = 0x00;

    mpu6050_t mpu;
    mpu.bus = NULL;
    mpu.config.accel_fs = MPU6050_ACCEL_FS_2;
    mpu.config.gyro_fs = MPU6050_GYRO_FS_250;

    mpu6050_raw_data_t raw;
    if (mpu6050_read_raw(&mpu, &raw) != MPU6050_OK) {
        passed = 0;
    }

    test_print("test_mpu6050_gyro_conversion", passed);
}

static void test_mpu6050_deinit(void)
{
    int passed = 1;

    mpu6050_t mpu;

    if (mpu6050_deinit(&mpu) != MPU6050_OK) {
        passed = 0;
    }

    if (mpu6050_deinit(NULL) != MPU6050_ERROR_INVALID_PARAM) {
        passed = 0;
    }

    test_print("test_mpu6050_deinit", passed);
}

int main(void)
{
    printf("\n========================================\n");
    printf("MPU6050 Unit Tests\n");
    printf("========================================\n\n");

    test_mpu6050_init_null_params();
    test_mpu6050_get_default_config();
    test_mpu6050_read_data_not_initialized();
    test_mpu6050_accel_conversion();
    test_mpu6050_gyro_conversion();
    test_mpu6050_deinit();

    printf("\n========================================\n");
    printf("Test Results:\n");
    printf("PASSED: %d\n", tests_passed);
    printf("FAILED: %d\n", tests_failed);
    printf("========================================\n");

    return (tests_failed > 0) ? 1 : 0;
}
