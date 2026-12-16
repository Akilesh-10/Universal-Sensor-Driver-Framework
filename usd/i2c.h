#ifndef I2C_H
#define I2C_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f407xx.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    I2C_1 = 0,
    I2C_2,
    I2C_3
} i2c_num_t;

typedef enum
{
    I2C_SPEED_STANDARD = 0,
    I2C_SPEED_FAST
} i2c_speed_t;

typedef struct
{
    i2c_speed_t speed;
    uint32_t timeout_ms;
    bool enable_irq;
    bool analog_filter;
} i2c_config_t;

typedef enum
{
    I2C_OK = 0,
    I2C_ERROR_INVALID_PARAM,
    I2C_ERROR_NOT_INITIALIZED,
    I2C_ERROR_BUSY,
    I2C_ERROR_TIMEOUT,
    I2C_ERROR_ARBITRATION_LOST,
    I2C_ERROR_NACK_RECEIVED,
    I2C_ERROR_BUS_ERROR,
    I2C_ERROR_DEVICE_NOT_READY
} i2c_result_t;

i2c_result_t i2c_init(i2c_num_t i2c, const i2c_config_t *config);
i2c_result_t i2c_deinit(i2c_num_t i2c);
i2c_result_t i2c_read_byte(i2c_num_t i2c, uint16_t device_addr, uint8_t *data);
i2c_result_t i2c_write_byte(i2c_num_t i2c, uint16_t device_addr, uint8_t data);
i2c_result_t i2c_read_reg(i2c_num_t i2c, uint16_t device_addr, uint8_t reg, uint8_t *data, uint16_t len);
i2c_result_t i2c_write_reg(i2c_num_t i2c, uint16_t device_addr, uint8_t reg, const uint8_t *data, uint16_t len);
i2c_result_t i2c_read_buffer(i2c_num_t i2c, uint16_t device_addr, uint8_t *data, uint16_t len);
i2c_result_t i2c_write_buffer(i2c_num_t i2c, uint16_t device_addr, const uint8_t *data, uint16_t len);
i2c_result_t i2c_device_ready(i2c_num_t i2c, uint16_t device_addr, uint8_t retries);
i2c_result_t i2c_bus_recover(i2c_num_t i2c);
bool i2c_is_busy(i2c_num_t i2c);

#ifdef __cplusplus
}
#endif

#endif
