#ifndef BMP280_H
#define BMP280_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"
#include "device_template.h"
#include "bus_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BMP280_I2C_ADDRESS_LOW  (0x76 << 1)
#define BMP280_I2C_ADDRESS_HIGH (0x77 << 1)

#define BMP280_REG_DIG_T1_LSB 0x88
#define BMP280_REG_DIG_T1_MSB 0x89
#define BMP280_REG_DIG_T2_LSB 0x8A
#define BMP280_REG_DIG_T2_MSB 0x8B
#define BMP280_REG_DIG_T3_LSB 0x8C
#define BMP280_REG_DIG_T3_MSB 0x8D

#define BMP280_REG_DIG_P1_LSB 0x8E
#define BMP280_REG_DIG_P1_MSB 0x8F
#define BMP280_REG_DIG_P2_LSB 0x90
#define BMP280_REG_DIG_P2_MSB 0x91
#define BMP280_REG_DIG_P3_LSB 0x92
#define BMP280_REG_DIG_P3_MSB 0x93
#define BMP280_REG_DIG_P4_LSB 0x94
#define BMP280_REG_DIG_P4_MSB 0x95
#define BMP280_REG_DIG_P5_LSB 0x96
#define BMP280_REG_DIG_P5_MSB 0x97
#define BMP280_REG_DIG_P6_LSB 0x98
#define BMP280_REG_DIG_P6_MSB 0x99
#define BMP280_REG_DIG_P7_LSB 0x9A
#define BMP280_REG_DIG_P7_MSB 0x9B
#define BMP280_REG_DIG_P8_LSB 0x9C
#define BMP280_REG_DIG_P8_MSB 0x9D
#define BMP280_REG_DIG_P9_LSB 0x9E
#define BMP280_REG_DIG_P9_MSB 0x9F

#define BMP280_REG_ID 0xD0
#define BMP280_REG_RESET 0xE0
#define BMP280_REG_CTRL_MEAS 0xF4
#define BMP280_REG_CTRL_FILT 0xF5
#define BMP280_REG_STATUS 0xF3

#define BMP280_REG_PRESS_MSB 0xF7
#define BMP280_REG_PRESS_LSB 0xF8
#define BMP280_REG_PRESS_XLSB 0xF9
#define BMP280_REG_TEMP_MSB 0xFA
#define BMP280_REG_TEMP_LSB 0xFB
#define BMP280_REG_TEMP_XLSB 0xFC

#define BMP280_CHIP_ID 0x58
#define BMP280_RESET_VALUE 0xB6

#define BMP280_MODE_NORMAL 0x03
#define BMP280_MODE_FORCED 0x01
#define BMP280_MODE_SLEEP 0x00

#define BMP280_OSRS_NONE 0x00
#define BMP280_OSRS_X1 0x01
#define BMP280_OSRS_X2 0x02
#define BMP280_OSRS_X4 0x03
#define BMP280_OSRS_X8 0x04
#define BMP280_OSRS_X16 0x05

#define BMP280_FILTER_OFF 0x00
#define BMP280_FILTER_X2 0x01
#define BMP280_FILTER_X4 0x02
#define BMP280_FILTER_X8 0x03
#define BMP280_FILTER_X16 0x04

#define BMP280_STATUS_MEAS_ACTIVE 0x08

typedef enum {
    BMP280_OK = 0,
    BMP280_ERROR_NOT_INITIALIZED,
    BMP280_ERROR_COMM_FAILED,
    BMP280_ERROR_INVALID_CHIP_ID,
    BMP280_ERROR_CRC_FAILED,
    BMP280_ERROR_TIMEOUT,
    BMP280_ERROR_INVALID_PARAM
} bmp280_result_t;

typedef struct {
    uint16_t dig_T1;
    int16_t dig_T2;
    int16_t dig_T3;
    uint16_t dig_P1;
    int16_t dig_P2;
    int16_t dig_P3;
    int16_t dig_P4;
    int16_t dig_P5;
    int16_t dig_P6;
    int16_t dig_P7;
    int16_t dig_P8;
    int16_t dig_P9;
} bmp280_calib_data_t;

typedef struct {
    uint8_t oversampling_temp;
    uint8_t oversampling_press;
    uint8_t filter_setting;
    uint8_t standby_time;
    uint8_t mode;
    uint32_t timeout_ms;
} bmp280_config_t;

typedef struct {
    float temperature;
    float pressure;
    uint32_t timestamp_ms;
} bmp280_data_t;

typedef struct {
    bus_interface_t *bus;
    bmp280_calib_data_t calib;
    bmp280_config_t config;
    uint8_t device_addr;
    bool initialized;
    uint32_t last_read_time;
} bmp280_t;

bmp280_result_t bmp280_init(bmp280_t *bmp, bus_interface_t *bus, uint8_t device_addr);
bmp280_result_t bmp280_deinit(bmp280_t *bmp);
bmp280_result_t bmp280_check_id(bmp280_t *bmp);
bmp280_result_t bmp280_reset(bmp280_t *bmp);
bmp280_result_t bmp280_read_calibration(bmp280_t *bmp);
bmp280_result_t bmp280_set_config(bmp280_t *bmp, const bmp280_config_t *config);
bmp280_result_t bmp280_read_data(bmp280_t *bmp, bmp280_data_t *data);
bmp280_result_t bmp280_read_temperature(bmp280_t *bmp, float *temperature);
bmp280_result_t bmp280_read_pressure(bmp280_t *bmp, float *pressure);
void bmp280_get_default_config(bmp280_config_t *config);

#ifdef __cplusplus
}
#endif

#endif
