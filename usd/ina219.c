#include "ina219.h"
#include <string.h>
#include "systick.h"

static uint16_t ina219_readRegister(ina219_t *ina, uint8_t reg);
static void ina219_writeRegister(ina219_t *ina, uint8_t reg, uint16_t value);
static ina219_result_t ina219_calculate_calibration(ina219_t *ina);

ina219_result_t ina219_init(ina219_t *ina, bus_interface_t *bus, uint8_t device_addr)
{
    if (ina == NULL || bus == NULL) {
        return INA219_ERROR_INVALID_PARAM;
    }

    ina->bus = bus;
    ina->device_addr = device_addr;
    ina->initialized = false;
    ina->last_read_time = 0;

    ina219_get_default_config(&ina->config);
    ina219_reset(ina);

    ina219_result_t result = ina219_calculate_calibration(ina);
    if (result != INA219_OK) {
        return result;
    }

    ina219_writeRegister(ina, INA219_REG_CALIBRATION, ina->config.calibration_value);
    ina219_writeRegister(ina, INA219_REG_CONFIG, ina->config.config_value);

    ina->initialized = true;
    ina->last_read_time = systick_get_ms();

    return INA219_OK;
}

ina219_result_t ina219_deinit(ina219_t *ina)
{
    if (ina == NULL) {
        return INA219_ERROR_INVALID_PARAM;
    }

    ina->initialized = false;
    memset(&ina->config, 0, sizeof(ina219_config_t));

    return INA219_OK;
}

ina219_result_t ina219_reset(ina219_t *ina)
{
    if (ina == NULL) {
        return INA219_ERROR_INVALID_PARAM;
    }

    ina219_writeRegister(ina, INA219_REG_CONFIG, INA219_CONFIG_RESET);
    systick_delay_ms(10);

    return INA219_OK;
}

ina219_result_t ina219_setCalib(ina219_t *ina, uint32_t shunt_resistance_mohm, uint32_t max_expected_current_ma)
{
    if (ina == NULL) {
        return INA219_ERROR_INVALID_PARAM;
    }

    if (shunt_resistance_mohm == 0 || max_expected_current_ma == 0) {
        return INA219_ERROR_INVALID_SHUNT;
    }

    ina->config.shunt_resistor_microohm = shunt_resistance_mohm * 1000;
    ina->config.max_current_milliamp = max_expected_current_ma;

    ina->config.current_lsb_milliamp = (uint8_t)((max_expected_current_ma + 32767) / 32768);
    if (ina->config.current_lsb_milliamp == 0) {
        ina->config.current_lsb_milliamp = 1;
    }

    ina219_calculate_calibration(ina);
    ina219_writeRegister(ina, INA219_REG_CALIBRATION, ina->config.calibration_value);

    return INA219_OK;
}

ina219_result_t ina219_setConfig(ina219_t *ina, const ina219_config_t *config)
{
    if (ina == NULL || config == NULL) {
        return INA219_ERROR_INVALID_PARAM;
    }

    ina->config.config_value = config->config_value;
    ina->config.calibration_value = config->calibration_value;

    ina219_writeRegister(ina, INA219_REG_CONFIG, ina->config.config_value);
    ina219_writeRegister(ina, INA219_REG_CALIBRATION, ina->config.calibration_value);

    return INA219_OK;
}

ina219_result_t ina219_read_data(ina219_t *ina, ina219_data_t *data)
{
    if (ina == NULL || data == NULL || !ina->initialized) {
        return INA219_ERROR_INVALID_PARAM;
    }

    uint16_t shunt_raw = ina219_readRegister(ina, INA219_REG_SHUNT_VOLTAGE);
    uint16_t bus_raw = ina219_readRegister(ina, INA219_REG_BUS_VOLTAGE);
    uint16_t current_raw = ina219_readRegister(ina, INA219_REG_CURRENT);
    uint16_t power_raw = ina219_readRegister(ina, INA219_REG_POWER);

    int16_t shunt_signed = (int16_t)shunt_raw;
    data->shunt_voltage_mv = (float)shunt_signed * 0.01f;
    data->bus_voltage_v = (float)((bus_raw >> 3) & 0xFFF) * 0.004f;

    int16_t current_signed = (int16_t)current_raw;
    data->current_ma = (float)current_signed * ina->config.current_lsb_milliamp;
    data->power_mw = (float)power_raw * (ina->config.current_lsb_milliamp * 20);

    data->timestamp_ms = systick_get_ms();
    ina->last_read_time = data->timestamp_ms;

    return INA219_OK;
}

ina219_result_t ina219_read_bus_voltage(ina219_t *ina, float *voltage)
{
    if (ina == NULL || voltage == NULL || !ina->initialized) {
        return INA219_ERROR_INVALID_PARAM;
    }

    uint16_t bus_raw = ina219_readRegister(ina, INA219_REG_BUS_VOLTAGE);
    *voltage = (float)((bus_raw >> 3) & 0xFFF) * 0.004f;

    return INA219_OK;
}

ina219_result_t ina219_read_shunt_voltage(ina219_t *ina, float *voltage)
{
    if (ina == NULL || voltage == NULL || !ina->initialized) {
        return INA219_ERROR_INVALID_PARAM;
    }

    uint16_t shunt_raw = ina219_readRegister(ina, INA219_REG_SHUNT_VOLTAGE);
    int16_t shunt_signed = (int16_t)shunt_raw;
    *voltage = (float)shunt_signed * 0.01f;

    return INA219_OK;
}

ina219_result_t ina219_read_current(ina219_t *ina, float *current)
{
    if (ina == NULL || current == NULL || !ina->initialized) {
        return INA219_ERROR_INVALID_PARAM;
    }

    uint16_t current_raw = ina219_readRegister(ina, INA219_REG_CURRENT);
    int16_t current_signed = (int16_t)current_raw;
    *current = (float)current_signed * ina->config.current_lsb_milliamp;

    return INA219_OK;
}

ina219_result_t ina219_read_power(ina219_t *ina, float *power)
{
    if (ina == NULL || power == NULL || !ina->initialized) {
        return INA219_ERROR_INVALID_PARAM;
    }

    uint16_t power_raw = ina219_readRegister(ina, INA219_REG_POWER);
    *power = (float)power_raw * (ina->config.current_lsb_milliamp * 20);

    return INA219_OK;
}

void ina219_get_default_config(ina219_config_t *config)
{
    if (config == NULL) {
        return;
    }

    config->config_value = 0x019F;
    config->calibration_value = 0x0530;
    config->shunt_resistor_microohm = INA219_DEFAULT_SHUNT_RESISTOR_MICROOHM;
    config->max_current_milliamp = INA219_DEFAULT_MAX_CURRENT_MILLIAMP;
    config->current_lsb_milliamp = INA219_CURRENT_LSB_MILLIAMP;
    config->timeout_ms = 100;
}

static uint16_t ina219_readRegister(ina219_t *ina, uint8_t reg)
{
    if (ina == NULL || ina->bus == NULL) {
        return 0;
    }

    uint8_t buf[2] = {0, 0};
    if (bus_read_registers(ina->bus, reg, buf, 2) != 0) {
        return 0;
    }

    return (uint16_t)((buf[0] << 8) | buf[1]);
}

static void ina219_writeRegister(ina219_t *ina, uint8_t reg, uint16_t value)
{
    if (ina == NULL || ina->bus == NULL) {
        return;
    }

    uint8_t buf[2];
    buf[0] = (uint8_t)(value >> 8);
    buf[1] = (uint8_t)(value & 0xFF);

    bus_write_registers(ina->bus, reg, buf, 2);
}

static ina219_result_t ina219_calculate_calibration(ina219_t *ina)
{
    uint32_t current_lsb = ina->config.max_current_milliamp / 32768;
    if (current_lsb == 0) {
        current_lsb = 1;
    }

    ina->config.current_lsb_milliamp = (uint8_t)current_lsb;

    uint32_t rshunt = ina->config.shunt_resistor_microohm;
    uint32_t cal_value = (40960000UL * 1000UL) / (current_lsb * rshunt);

    ina->config.calibration_value = (cal_value > 0xFFFE) ? 0xFFFE : (uint16_t)cal_value;

    return INA219_OK;
}
