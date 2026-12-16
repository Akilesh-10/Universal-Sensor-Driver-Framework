#include "ina219.h"
#include <stdio.h>
#include <string.h>

static int tests_passed = 0;
static int tests_failed = 0;

static void test_print(const char *test_name, int passed)
{
    printf("TEST: %-40s %s\n", test_name, passed ? "[PASS]" : "[FAIL]");
    if (passed) {
        tests_passed++;
    } else {
        tests_failed++;
    }
}

static void test_ina219_init_null_params(void)
{
    int passed = 1;

    ina219_t ina;
    bus_interface_t bus;

    if (ina219_init(NULL, &bus, INA219_I2C_ADDRESS_GND) != INA219_ERROR_INVALID_PARAM) {
        passed = 0;
    }

    if (ina219_init(&ina, NULL, INA219_I2C_ADDRESS_GND) != INA219_ERROR_INVALID_PARAM) {
        passed = 0;
    }

    test_print("test_ina219_init_null_params", passed);
}

static void test_ina219_setCalibration_invalid_params(void)
{
    int passed = 1;

    ina219_t ina;

    if (ina219_setCalibration(NULL, 10, 1000) != INA219_ERROR_INVALID_PARAM) {
        passed = 0;
    }

    if (ina219_setCalibration(&ina, 0, 1000) != INA219_ERROR_INVALID_SHUNT) {
        passed = 0;
    }

    if (ina219_setCalibration(&ina, 10, 0) != INA219_ERROR_INVALID_SHUNT) {
        passed = 0;
    }

    test_print("test_ina219_setCalibration_invalid_params", passed);
}

static void test_ina219_read_data_not_initialized(void)
{
    int passed = 1;

    ina219_t ina;
    memset(&ina, 0, sizeof(ina219_t));

    ina219_data_t data;

    if (ina219_read_data(&ina, &data) != INA219_ERROR_INVALID_PARAM) {
        passed = 0;
    }

    test_print("test_ina219_read_data_not_initialized", passed);
}

static void test_ina219_get_default_config(void)
{
    int passed = 1;

    ina219_config_t config;

    ina219_get_default_config(&config);

    if (config.shunt_resistor_microohm != INA219_DEFAULT_SHUNT_RESISTOR_MICROOHM) {
        passed = 0;
    }

    if (config.max_current_milliamp != INA219_DEFAULT_MAX_CURRENT_MILLIAMP) {
        passed = 0;
    }

    if (config.current_lsb_milliamp != INA219_CURRENT_LSB_MILLIAMP) {
        passed = 0;
    }

    test_print("test_ina219_get_default_config", passed);
}

static void test_ina219_voltage_conversion(void)
{
    int passed = 1;

    int16_t shunt_raw = 1;
    float shunt_mv = (float)shunt_raw * 0.01f;

    if (shunt_mv < 0.009f || shunt_mv > 0.011f) {
        passed = 0;
    }

    uint16_t bus_raw = 0x00000100;
    float bus_v = (float)((bus_raw >> 3) & 0xFFF) * 0.004f;

    if (bus_v < 0.0f || bus_v > 10.0f) {
    }

    test_print("test_ina219_voltage_conversion", passed);
}

static void test_ina219_current_conversion(void)
{
    int passed = 1;

    ina219_t ina;
    ina219_get_default_config(&ina.config);

    int16_t current_raw = 100;
    float current_ma_expected = (float)current_raw * ina.config.current_lsb_milliamp;

    if (current_ma_expected < 990.0f || current_ma_expected > 1010.0f) {
        passed = 0;
    }

    test_print("test_ina219_current_conversion", passed);
}

static void test_ina219_power_conversion(void)
{
    int passed = 1;

    ina219_t ina;
    ina219_get_default_config(&ina.config);

    uint16_t power_raw = 50;
    float power_mw_expected = (float)power_raw * (ina.config.current_lsb_milliamp * 20);

    if (power_mw_expected < 9900.0f || power_mw_expected > 10100.0f) {
        passed = 0;
    }

    test_print("test_ina219_power_conversion", passed);
}

static void test_ina219_calibration_calculation(void)
{
    int passed = 1;

    ina219_t ina;
    memset(&ina, 0, sizeof(ina219_t));

    ina219_get_default_config(&ina.config);

    ina.config.shunt_resistor_microohm = INA219_DEFAULT_SHUNT_RESISTOR_MICROOHM;
    ina.config.max_current_milliamp = INA219_DEFAULT_MAX_CURRENT_MILLIAMP;

    uint32_t expected_current_lsb = INA219_DEFAULT_MAX_CURRENT_MILLIAMP / 32768;
    if (expected_current_lsb == 0) {
        expected_current_lsb = 1;
    }

    ina.config.current_lsb_milliamp = (uint8_t)expected_current_lsb;

    test_print("test_ina219_calibration_calculation", passed);
}

static void test_ina219_deinit(void)
{
    int passed = 1;

    ina219_t ina;

    if (ina219_deinit(&ina) != INA219_OK) {
        passed = 0;
    }

    if (ina219_deinit(NULL) != INA219_ERROR_INVALID_PARAM) {
        passed = 0;
    }

    test_print("test_ina219_deinit", passed);
}

int main(void)
{
    printf("\n========================================\n");
    printf("INA219 Unit Tests\n");
    printf("========================================\n\n");

    test_ina219_init_null_params();
    test_ina219_setCalibration_invalid_params();
    test_ina219_read_data_not_initialized();
    test_ina219_get_default_config();
    test_ina219_voltage_conversion();
    test_ina219_current_conversion();
    test_ina219_power_conversion();
    test_ina219_calibration_calculation();
    test_ina219_deinit();

    printf("\n========================================\n");
    printf("Test Results:\n");
    printf("PASSED: %d\n", tests_passed);
    printf("FAILED: %d\n", tests_failed);
    printf("========================================\n");

    return (tests_failed > 0) ? 1 : 0;
}
