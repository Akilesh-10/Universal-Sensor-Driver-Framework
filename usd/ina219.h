#ifndef INA219_H
#define INA219_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"
#include "device_template.h"

#ifdef __cplusplus
extern "C" {
#endif

#define INA219_I2C_ADDRESS_GND (0x40 << 1)
#define INA219_I2C_ADDRESS_VCC (0x41 << 1)
#define INA219_I2C_ADDRESS_SDA (0x42 << 1)
#define INA219_I2C_ADDRESS_SCL (0x43 << 1)

#define INA219_REG_CONFIG 0x00
#define INA219_REG_SHUNT_VOLTAGE 0x01
#define INA219_REG_BUS_VOLTAGE 0x02
#define INA219_REG_POWER 0x03
#define INA219_REG_CURRENT 0x04
#define INA219_REG_CALIBRATION 0x05

#define INA219_CONFIG_RESET 0x8000
#define INA219_CONFIG_BUS_VOLTAGERANGE_MASK 0x2000
#define INA219_CONFIG_GAIN_MASK 0x1800
#define INA219_CONFIG_GAIN_1_40MV 0x0000
#define INA219_CONFIG_GAIN_2_80MV 0x0800
#define INA219_CONFIG_GAIN_4_160MV 0x1000
#define INA219_CONFIG_GAIN_8_320MV 0x1800
#define INA219_CONFIG_BADISRANGE 0x0400
#define INA219_CONFIG_SADCRESET_B 11
#define INA219_CONFIG_SADCRESET_MASK 0x0780
#define INA219_CONFIG_CADCRESET_B 8
#define INA219_CONFIG_CADCRESET_MASK 0x0070
#define INA219_CONFIG_SMODE_TRIG 0x0000
#define INA219_CONFIG_SMODE_SUM 0x0004
#define INA219_CONFIG_MODE_MASK 0x0007
#define INA219_CONFIG_MODE_POWERDOWN 0x0000
#define INA219_CONFIG_MODE_128SAMP 0x0001
#define INA219_CONFIG_MODE_64SAMP 0x0005
#define INA219_CONFIG_MODE_128SAMP_BOTH 0x0007

#define INA219_BUS_VOLTAGE_SHUNT_ON 0x01
#define INA219_BUS_VOLTAGE_OVF 0x01
#define INA219_BUS_VOLTAGE_CNVR 0x02
#define INA219_BUS_VOLTAGE_RANGE_MASK 0xFFF8

#define INA219_DEFAULT_SHUNT_RESISTOR_MICROOHM 10000
#define INA219_DEFAULT_MAX_CURRENT_MILLIAMP 2000
#define INA219_CURRENT_LSB_MILLIAMP 10

typedef enum {
    INA219_OK = 0,
    INA219_ERROR_NOT_INITIALIZED,
    INA219_ERROR_COMM_FAILED,
    INA219_ERROR_INVALID_PARAM,
    INA219_ERROR_INVALID_SHUNT,
    INA219_ERROR_CALIBRATION_FAILED
} ina219_result_t;

typedef struct {
    uint16_t config_value;
    uint16_t calibration_value;
    uint32_t shunt_resistor_microohm;
    uint32_t max_current_milliamp;
    uint8_t current_lsb_milliamp;
    uint32_t timeout_ms;
} ina219_config_t;

typedef struct {
    float shunt_voltage_mv;
    float bus_voltage_v;
    float current_ma;
    float power_mw;
    uint32_t timestamp_ms;
} ina219_data_t;

typedef struct {
    device_template_t *device;
    bus_interface_t *bus;
    ina219_config_t config;
    uint8_t device_addr;
    bool initialized;
    uint32_t last_read_time;
} ina219_t;

ina219_result_t ina219_init(ina219_t *ina, bus_interface_t *bus, uint8_t device_addr);
ina219_result_t ina219_deinit(ina219_t *ina);
ina219_result_t ina219_reset(ina219_t *ina);
ina219_result_t ina219_set_calibration(ina219_t *ina, uint32_t shunt_resistance_mohm,
                                       uint32_t max_expected_current_ma);
ina219_result_t ina219_setConfig(ina219_t *ina, const ina219_config_t *config);
ina219_result_t ina219_read_data(ina219_t *ina, ina219_data_t *data);
ina219_result_t ina219_read_bus_voltage(ina219_t *ina, float *voltage);
ina219_result_t ina219_read_shunt_voltage(ina219_t *ina, float *voltage);
ina219_result_t ina219_read_current(ina219_t *ina, float *current);
ina219_result_t ina219_read_power(ina219_t *ina, float *power);
void ina219_get_default_config(ina219_config_t *config);

#ifdef __cplusplus
}
#endif

#endif
