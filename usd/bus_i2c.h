#ifndef BUS_I2C_H
#define BUS_I2C_H

#include "bus_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

bus_interface_t *bus_i2c_init(
    i2c_num_t i2c_num,
    uint16_t device_addr
);

i2c_result_t bus_i2c_recover(
    i2c_num_t i2c_num
);

i2c_result_t bus_i2c_device_ready(
    i2c_num_t i2c_num,
    uint16_t device_addr,
    uint8_t retries
);

#ifdef __cplusplus
}
#endif

#endif
