#include "bmp280.h"
#include <string.h>
#include "systick.h"

static bmp280_result_t bmp280_compensate_temp(bmp280_t *bmp, uint32_t raw_temp, int32_t *t_fine);
static bmp280_result_t bmp280_compensate_press(bmp280_t *bmp, uint32_t raw_press, int32_t t_fine, uint32_t *comp_press);
static uint8_t bmp280_ctrl_meas_value(const bmp280_t *bmp);
static uint8_t bmp280_ctrl_filt_value(const bmp280_t *bmp);

bmp280_result_t bmp280_init(bmp280_t *bmp, bus_interface_t *bus, uint8_t device_addr)
{
    if (bmp == NULL || bus == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    bmp->bus = bus;
    bmp->device_addr = device_addr;
    bmp->initialized = false;
    bmp->last_read_time = 0;
    bmp280_get_default_config(&bmp->config);

    if (bmp280_check_id(bmp) != BMP280_OK) {
        return BMP280_ERROR_INVALID_CHIP_ID;
    }

    if (bmp280_reset(bmp) != BMP280_OK) {
        return BMP280_ERROR_COMM_FAILED;
    }

    systick_delay_ms(3);

    if (bmp280_read_calibration(bmp) != BMP280_OK) {
        return BMP280_ERROR_COMM_FAILED;
    }

    if (bmp280_set_config(bmp, &bmp->config) != BMP280_OK) {
        return BMP280_ERROR_COMM_FAILED;
    }

    bmp->initialized = true;
    bmp->last_read_time = systick_get_ms();

    return BMP280_OK;
}

bmp280_result_t bmp280_deinit(bmp280_t *bmp)
{
    if (bmp == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    bmp->initialized = false;
    memset(&bmp->calib, 0, sizeof(bmp->calib));
    return BMP280_OK;
}

bmp280_result_t bmp280_check_id(bmp280_t *bmp)
{
    if (bmp == NULL || bmp->bus == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    uint8_t id = 0;
    if (bus_read_register(bmp->bus, BMP280_REG_ID, &id) != SENSOR_STATUS_OK) {
        return BMP280_ERROR_COMM_FAILED;
    }

    return id == BMP280_CHIP_ID ? BMP280_OK : BMP280_ERROR_INVALID_CHIP_ID;
}

bmp280_result_t bmp280_reset(bmp280_t *bmp)
{
    if (bmp == NULL || bmp->bus == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    if (bus_write_register(bmp->bus, BMP280_REG_RESET, BMP280_RESET_VALUE) != SENSOR_STATUS_OK) {
        return BMP280_ERROR_COMM_FAILED;
    }

    return BMP280_OK;
}

bmp280_result_t bmp280_read_calibration(bmp280_t *bmp)
{
    if (bmp == NULL || bmp->bus == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    uint8_t bytes[24];
    if (bus_read_registers(bmp->bus, BMP280_REG_DIG_T1_LSB, bytes, sizeof(bytes)) != SENSOR_STATUS_OK) {
        return BMP280_ERROR_COMM_FAILED;
    }

    bmp->calib.dig_T1 = (uint16_t)((uint16_t)bytes[1] << 8 | bytes[0]);
    bmp->calib.dig_T2 = (int16_t)((uint16_t)bytes[3] << 8 | bytes[2]);
    bmp->calib.dig_T3 = (int16_t)((uint16_t)bytes[5] << 8 | bytes[4]);
    bmp->calib.dig_P1 = (uint16_t)((uint16_t)bytes[7] << 8 | bytes[6]);
    bmp->calib.dig_P2 = (int16_t)((uint16_t)bytes[9] << 8 | bytes[8]);
    bmp->calib.dig_P3 = (int16_t)((uint16_t)bytes[11] << 8 | bytes[10]);
    bmp->calib.dig_P4 = (int16_t)((uint16_t)bytes[13] << 8 | bytes[12]);
    bmp->calib.dig_P5 = (int16_t)((uint16_t)bytes[15] << 8 | bytes[14]);
    bmp->calib.dig_P6 = (int16_t)((uint16_t)bytes[17] << 8 | bytes[16]);
    bmp->calib.dig_P7 = (int16_t)((uint16_t)bytes[19] << 8 | bytes[18]);
    bmp->calib.dig_P8 = (int16_t)((uint16_t)bytes[21] << 8 | bytes[20]);
    bmp->calib.dig_P9 = (int16_t)((uint16_t)bytes[23] << 8 | bytes[22]);

    return BMP280_OK;
}

bmp280_result_t bmp280_set_config(bmp280_t *bmp, const bmp280_config_t *config)
{
    if (bmp == NULL || config == NULL || bmp->bus == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    bmp280_config_t previous = bmp->config;
    bmp->config = *config;

    uint8_t ctrl_meas = bmp280_ctrl_meas_value(bmp);
    uint8_t ctrl_filt = bmp280_ctrl_filt_value(bmp);

    if (bus_write_register(bmp->bus, BMP280_REG_CTRL_FILT, ctrl_filt) != SENSOR_STATUS_OK ||
        bus_write_register(bmp->bus, BMP280_REG_CTRL_MEAS, ctrl_meas) != SENSOR_STATUS_OK) {
        bmp->config = previous;
        return BMP280_ERROR_COMM_FAILED;
    }

    return BMP280_OK;
}

bmp280_result_t bmp280_read_data(bmp280_t *bmp, bmp280_data_t *data)
{
    if (bmp == NULL || data == NULL || bmp->bus == NULL || !bmp->initialized) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    uint8_t bytes[6];
    if (bus_read_registers(bmp->bus, BMP280_REG_PRESS_MSB, bytes, sizeof(bytes)) != SENSOR_STATUS_OK) {
        return BMP280_ERROR_COMM_FAILED;
    }

    uint32_t raw_press = ((uint32_t)bytes[0] << 12) |
                         ((uint32_t)bytes[1] << 4) |
                         ((uint32_t)bytes[2] >> 4);
    uint32_t raw_temp = ((uint32_t)bytes[3] << 12) |
                        ((uint32_t)bytes[4] << 4) |
                        ((uint32_t)bytes[5] >> 4);

    int32_t t_fine;
    if (bmp280_compensate_temp(bmp, raw_temp, &t_fine) != BMP280_OK) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    uint32_t pressure;
    if (bmp280_compensate_press(bmp, raw_press, t_fine, &pressure) != BMP280_OK) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    int32_t temperature_centi = (t_fine * 5 + 128) >> 8;
    data->temperature = (float)temperature_centi / 100.0f;
    data->pressure = (float)pressure / 256.0f;
    data->timestamp_ms = systick_get_ms();
    bmp->last_read_time = data->timestamp_ms;

    return BMP280_OK;
}

bmp280_result_t bmp280_read_temperature(bmp280_t *bmp, float *temperature)
{
    if (bmp == NULL || temperature == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    bmp280_data_t data;
    bmp280_result_t result = bmp280_read_data(bmp, &data);
    if (result == BMP280_OK) {
        *temperature = data.temperature;
    }

    return result;
}

bmp280_result_t bmp280_read_pressure(bmp280_t *bmp, float *pressure)
{
    if (bmp == NULL || pressure == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    bmp280_data_t data;
    bmp280_result_t result = bmp280_read_data(bmp, &data);
    if (result == BMP280_OK) {
        *pressure = data.pressure;
    }

    return result;
}

void bmp280_get_default_config(bmp280_config_t *config)
{
    if (config == NULL) {
        return;
    }

    config->oversampling_temp = BMP280_OSRS_X4;
    config->oversampling_press = BMP280_OSRS_X8;
    config->filter_setting = BMP280_FILTER_X4;
    config->standby_time = 0;
    config->mode = BMP280_MODE_NORMAL;
    config->timeout_ms = 100;
}

static bmp280_result_t bmp280_compensate_temp(bmp280_t *bmp, uint32_t raw_temp, int32_t *t_fine)
{
    if (bmp == NULL || t_fine == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    int32_t adc = (int32_t)(raw_temp >> 3);
    int32_t var1 = ((adc - ((int32_t)bmp->calib.dig_T1 << 1)) *
                    (int32_t)bmp->calib.dig_T2) >> 11;

    adc = (int32_t)(raw_temp >> 4) - (int32_t)bmp->calib.dig_T1;
    int32_t var2 = (((adc * adc) >> 12) * (int32_t)bmp->calib.dig_T3) >> 14;

    *t_fine = var1 + var2;
    return BMP280_OK;
}

static bmp280_result_t bmp280_compensate_press(bmp280_t *bmp, uint32_t raw_press, int32_t t_fine, uint32_t *comp_press)
{
    if (bmp == NULL || comp_press == NULL) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    int64_t var1 = (int64_t)t_fine - 128000;
    int64_t var2 = var1 * var1 * bmp->calib.dig_P6;
    var2 += (var1 * bmp->calib.dig_P5) << 17;
    var2 += (int64_t)bmp->calib.dig_P4 << 35;

    var1 = ((var1 * var1 * bmp->calib.dig_P3) >> 8) +
           ((var1 * bmp->calib.dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1) * bmp->calib.dig_P1) >> 33;

    if (var1 == 0) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    int64_t pressure = 1048576 - (int64_t)raw_press;
    pressure = (((pressure << 31) - var2) * 3125) / var1;

    var1 = ((int64_t)bmp->calib.dig_P9 * (pressure >> 13) * (pressure >> 13)) >> 25;
    var2 = ((int64_t)bmp->calib.dig_P8 * pressure) >> 19;
    pressure = ((pressure + var1 + var2) >> 8) + ((int64_t)bmp->calib.dig_P7 << 4);

    if (pressure < 0 || pressure > UINT32_MAX) {
        return BMP280_ERROR_INVALID_PARAM;
    }

    *comp_press = (uint32_t)pressure;
    return BMP280_OK;
}

static uint8_t bmp280_ctrl_meas_value(const bmp280_t *bmp)
{
    return (uint8_t)(((bmp->config.oversampling_temp & 0x07) << 5) |
                     ((bmp->config.oversampling_press & 0x07) << 2) |
                     (bmp->config.mode & 0x03));
}

static uint8_t bmp280_ctrl_filt_value(const bmp280_t *bmp)
{
    return (uint8_t)(((bmp->config.standby_time & 0x07) << 5) |
                     ((bmp->config.filter_setting & 0x07) << 2));
}
