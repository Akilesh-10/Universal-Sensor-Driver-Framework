#include <stddef.h>

#include "bus_interface.h"
#include "bus_spi.h"
#include "i2c.h"
#include "spi.h"

#define BUS_SPI_TIMEOUT_MS 100U

static inline uint16_t to_7bit_addr(uint16_t addr)
{
    return (addr > 0x7F) ? (uint16_t)(addr >> 1) : addr;
}

int bus_read_register(bus_interface_t *bus, uint8_t reg, uint8_t *data)
{
    if (bus == NULL || data == NULL) {
        return -1;
    }

    if (bus->type == BUS_TYPE_I2C) {
        uint16_t addr = to_7bit_addr(bus->device_addr);
        return (int)i2c_read_reg(bus->i2c_num, addr, reg, data, 1);
    } else if (bus->type == BUS_TYPE_SPI) {
        uint8_t tx[2] = {(uint8_t)(reg | 0x80), 0x00};
        uint8_t rx[2] = {0, 0};

        if (bus->cs_auto_control) {
            bus_spi_assert_cs(bus);
        }

        spi_result_t result = spi_transfer(
            bus->spi_num,
            tx,
            rx,
            2,
            BUS_SPI_TIMEOUT_MS
        );

        if (bus->cs_auto_control) {
            bus_spi_deassert_cs(bus);
        }

        if (result != SPI_OK) {
            return (int)result;
        }

        *data = rx[1];
        return 0;
    }

    return -1;
}

int bus_write_register(bus_interface_t *bus, uint8_t reg, uint8_t data)
{
    if (bus == NULL) {
        return -1;
    }

    if (bus->type == BUS_TYPE_I2C) {
        uint16_t addr = to_7bit_addr(bus->device_addr);
        return (int)i2c_write_reg(bus->i2c_num, addr, reg, &data, 1);
    } else if (bus->type == BUS_TYPE_SPI) {
        uint8_t tx[2] = {(uint8_t)(reg & 0x7F), data};
        uint8_t rx[2] = {0, 0};

        if (bus->cs_auto_control) {
            bus_spi_assert_cs(bus);
        }

        spi_result_t result = spi_transfer(
            bus->spi_num,
            tx,
            rx,
            2,
            BUS_SPI_TIMEOUT_MS
        );

        if (bus->cs_auto_control) {
            bus_spi_deassert_cs(bus);
        }

        return (int)result;
    }

    return -1;
}

int bus_read_registers(
    bus_interface_t *bus,
    uint8_t reg,
    uint8_t *data,
    uint16_t len)
{
    if (bus == NULL || data == NULL || len == 0) {
        return -1;
    }

    if (bus->type == BUS_TYPE_I2C) {
        uint16_t addr = to_7bit_addr(bus->device_addr);
        return (int)i2c_read_reg(bus->i2c_num, addr, reg, data, len);
    } else if (bus->type == BUS_TYPE_SPI) {
        if (len > 62) {
            return -1;
        }

        uint8_t tx[64] = {0};
        uint8_t rx[64] = {0};
        tx[0] = (uint8_t)(reg | 0x80);

        if (bus->cs_auto_control) {
            bus_spi_assert_cs(bus);
        }

        spi_result_t result = spi_transfer(
            bus->spi_num,
            tx,
            rx,
            (uint16_t)(len + 1),
            BUS_SPI_TIMEOUT_MS
        );

        if (bus->cs_auto_control) {
            bus_spi_deassert_cs(bus);
        }

        if (result != SPI_OK) {
            return (int)result;
        }

        for (uint16_t i = 0; i < len; i++) {
            data[i] = rx[i + 1];
        }

        return 0;
    }

    return -1;
}

int bus_write_registers(
    bus_interface_t *bus,
    uint8_t reg,
    const uint8_t *data,
    uint16_t len)
{
    if (bus == NULL || data == NULL || len == 0) {
        return -1;
    }

    if (bus->type == BUS_TYPE_I2C) {
        uint16_t addr = to_7bit_addr(bus->device_addr);
        return (int)i2c_write_reg(bus->i2c_num, addr, reg, data, len);
    } else if (bus->type == BUS_TYPE_SPI) {
        if (len > 62) {
            return -1;
        }

        uint8_t tx[64] = {0};
        uint8_t rx[64] = {0};
        tx[0] = (uint8_t)(reg & 0x7F);

        for (uint16_t i = 0; i < len; i++) {
            tx[i + 1] = data[i];
        }

        if (bus->cs_auto_control) {
            bus_spi_assert_cs(bus);
        }

        spi_result_t result = spi_transfer(
            bus->spi_num,
            tx,
            rx,
            (uint16_t)(len + 1),
            BUS_SPI_TIMEOUT_MS
        );

        if (bus->cs_auto_control) {
            bus_spi_deassert_cs(bus);
        }

        return (int)result;
    }

    return -1;
}

int bus_transfer(
    bus_interface_t *bus,
    const uint8_t *tx_data,
    uint8_t *rx_data,
    uint16_t len)
{
    if (bus == NULL || bus->type != BUS_TYPE_SPI) {
        return -1;
    }

    if (bus->cs_auto_control) {
        bus_spi_assert_cs(bus);
    }

    spi_result_t result = spi_transfer(
        bus->spi_num,
        tx_data,
        rx_data,
        len,
        BUS_SPI_TIMEOUT_MS
    );

    if (bus->cs_auto_control) {
        bus_spi_deassert_cs(bus);
    }

    return (int)result;
}
