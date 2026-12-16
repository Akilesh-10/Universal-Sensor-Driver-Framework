#ifndef BUS_INTERFACE_H
#define BUS_INTERFACE_H

#include <stdint.h>
#include <stdbool.h>
#include "i2c.h"
#include "spi.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BUS_TYPE_I2C = 0,
    BUS_TYPE_SPI
} bus_type_t;

typedef struct {
    bus_type_t type;
    union {
        i2c_num_t i2c_num;
        spi_num_t spi_num;
    };
    uint16_t device_addr;
    bool cs_auto_control;
} bus_interface_t;

int bus_read_register(bus_interface_t *bus, uint8_t reg, uint8_t *data);

int bus_write_register(bus_interface_t *bus, uint8_t reg, uint8_t data);

int bus_read_registers(bus_interface_t *bus, uint8_t reg, uint8_t *data, uint16_t len);

int bus_write_registers(bus_interface_t *bus, uint8_t reg, const uint8_t *data, uint16_t len);

int bus_transfer(bus_interface_t *bus, const uint8_t *tx_data, uint8_t *rx_data, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif