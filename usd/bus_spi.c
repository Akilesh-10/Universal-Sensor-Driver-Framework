#include "bus_spi.h"
#include <stdlib.h>

bus_interface_t *bus_spi_init(
    spi_num_t spi_num,
    uint16_t cs_pin,
    bool auto_cs)
{
    bus_interface_t *bus = (bus_interface_t *)malloc(sizeof(bus_interface_t));

    if (bus == NULL) {
        return NULL;
    }

    bus->type = BUS_TYPE_SPI;
    bus->spi_num = spi_num;
    bus->device_addr = cs_pin;
    bus->cs_auto_control = auto_cs;

    return bus;
}

void bus_spi_assert_cs(bus_interface_t *bus)
{
    if (bus == NULL || bus->type != BUS_TYPE_SPI) {
        return;
    }

    if (bus->cs_auto_control) {
        spi_cs_control(bus->spi_num, true);
    }
}

void bus_spi_deassert_cs(bus_interface_t *bus)
{
    if (bus == NULL || bus->type != BUS_TYPE_SPI) {
        return;
    }

    if (bus->cs_auto_control) {
        spi_cs_control(bus->spi_num, false);
    }
}
