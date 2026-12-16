#ifndef BUS_SPI_H
#define BUS_SPI_H

#include "bus_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

bus_interface_t *bus_spi_init(
    spi_num_t spi_num,
    uint16_t cs_pin,
    bool auto_cs
);

void bus_spi_assert_cs(bus_interface_t *bus);

void bus_spi_deassert_cs(bus_interface_t *bus);

#ifdef __cplusplus
}
#endif

#endif
