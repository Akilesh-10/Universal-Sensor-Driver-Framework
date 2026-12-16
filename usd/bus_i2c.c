#include "bus_i2c.h"
#include <stddef.h>

#define BUS_I2C_MAX_INSTANCES 8U

static bus_interface_t i2c_bus_pool[BUS_I2C_MAX_INSTANCES];
static uint8_t i2c_bus_pool_used = 0U;

bus_interface_t *bus_i2c_init(i2c_num_t i2c_num, uint16_t device_addr)
{
    if (i2c_num < I2C_1 || i2c_num > I2C_3)
        return NULL;

    if (device_addr > 0x7FU)
        return NULL;

    if (i2c_bus_pool_used >= BUS_I2C_MAX_INSTANCES)
        return NULL;

    bus_interface_t *bus = &i2c_bus_pool[i2c_bus_pool_used++];
    bus->type = BUS_TYPE_I2C;
    bus->i2c_num = i2c_num;
    bus->device_addr = device_addr;
    bus->cs_auto_control = false;

    return bus;
}

i2c_result_t bus_i2c_recover(i2c_num_t i2c_num)
{
    return i2c_bus_recover(i2c_num);
}

i2c_result_t bus_i2c_device_ready(
    i2c_num_t i2c_num,
    uint16_t device_addr,
    uint8_t retries)
{
    return i2c_device_ready(
        i2c_num,
        device_addr,
        retries
    );
}
