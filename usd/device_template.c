#include "device_template.h"
#include "i2c.h"
#include "systick.h"
#include <string.h>

static sensor_status_t map_i2c_result(i2c_result_t result)
{
    switch (result)
    {
        case I2C_OK:
            return SENSOR_STATUS_OK;

        case I2C_ERROR_TIMEOUT:
            return SENSOR_STATUS_TIMEOUT;

        case I2C_ERROR_DEVICE_NOT_READY:
        case I2C_ERROR_NACK_RECEIVED:
            return SENSOR_STATUS_DEVICE_NOT_FOUND;

        case I2C_ERROR_INVALID_PARAM:
            return SENSOR_STATUS_INVALID_DATA;

        default:
            return SENSOR_STATUS_COMM_ERROR;
    }
}

sensor_status_t device_init(
    device_template_t *device,
    sensor_id_t id,
    bus_interface_t *bus)
{
    if (device == NULL || bus == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    memset(device, 0, sizeof(*device));

    device->device_id = id;
    device->bus = bus;
    device->state = DEVICE_STATE_READY;

    return SENSOR_STATUS_OK;
}

sensor_status_t device_read(
    device_template_t *device,
    sensor_data_t *data)
{
    if (device == NULL || data == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->read == NULL)
    {
        return SENSOR_STATUS_NOT_READY;
    }

    device->state = DEVICE_STATE_ACTIVE;

    sensor_status_t status =
        device->read(device, data);

    if (status == SENSOR_STATUS_OK)
    {
        device->state = DEVICE_STATE_READY;
    }
    else
    {
        device->state = DEVICE_STATE_ERROR;
        device->error.error_count++;
        device->error.last_error_timestamp =
            systick_get_ms();
    }

    return status;
}

sensor_status_t device_write(
    device_template_t *device,
    const sensor_data_t *data)
{
    if (device == NULL || data == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->write == NULL)
    {
        return SENSOR_STATUS_NOT_READY;
    }

    return device->write(device, data);
}

sensor_status_t device_reset(
    device_template_t *device)
{
    if (device == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->reset == NULL)
    {
        return SENSOR_STATUS_NOT_READY;
    }

    return device->reset(device);
}

sensor_status_t device_self_test(
    device_template_t *device)
{
    if (device == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->self_test == NULL)
    {
        return SENSOR_STATUS_NOT_READY;
    }

    return device->self_test(device);
}

device_state_t device_get_state(
    const device_template_t *device)
{
    if (device == NULL)
    {
        return DEVICE_STATE_UNINITIALIZED;
    }

    return device->state;
}

sensor_status_t device_get_capability(
    const device_template_t *device,
    sensor_capability_t *cap)
{
    if (device == NULL || cap == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->get_capability != NULL)
    {
        return device->get_capability(
            device,
            cap
        );
    }

    *cap = device->capability;

    return SENSOR_STATUS_OK;
}

sensor_status_t device_set_config(
    device_template_t *device,
    const sensor_config_t *config)
{
    if (device == NULL || config == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->set_config != NULL)
    {
        return device->set_config(
            device,
            config
        );
    }

    device->config = *config;

    return SENSOR_STATUS_OK;
}

sensor_status_t device_deinit(
    device_template_t *device)
{
    if (device == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->deinit != NULL)
    {
        return device->deinit(device);
    }

    device->state =
        DEVICE_STATE_UNINITIALIZED;

    return SENSOR_STATUS_OK;
}

sensor_status_t device_read_register(
    device_template_t *device,
    uint8_t reg,
    uint8_t *data)
{
    if (device == NULL ||
        device->bus == NULL ||
        data == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->bus->type != BUS_TYPE_I2C)
    {
        return SENSOR_STATUS_COMM_ERROR;
    }

    i2c_result_t result =
        i2c_read_reg(
            device->bus->i2c_num,
            device->bus->device_addr,
            reg,
            data,
            1U
        );

    return map_i2c_result(result);
}

sensor_status_t device_write_register(
    device_template_t *device,
    uint8_t reg,
    uint8_t data)
{
    if (device == NULL ||
        device->bus == NULL)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->bus->type != BUS_TYPE_I2C)
    {
        return SENSOR_STATUS_COMM_ERROR;
    }

    i2c_result_t result =
        i2c_write_reg(
            device->bus->i2c_num,
            device->bus->device_addr,
            reg,
            &data,
            1U
        );

    return map_i2c_result(result);
}

sensor_status_t device_read_registers(
    device_template_t *device,
    uint8_t reg,
    uint8_t *data,
    uint16_t len)
{
    if (device == NULL ||
        device->bus == NULL ||
        data == NULL ||
        len == 0U)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->bus->type != BUS_TYPE_I2C)
    {
        return SENSOR_STATUS_COMM_ERROR;
    }

    i2c_result_t result =
        i2c_read_reg(
            device->bus->i2c_num,
            device->bus->device_addr,
            reg,
            data,
            len
        );

    return map_i2c_result(result);
}

sensor_status_t device_write_registers(
    device_template_t *device,
    uint8_t reg,
    const uint8_t *data,
    uint16_t len)
{
    if (device == NULL ||
        device->bus == NULL ||
        data == NULL ||
        len == 0U)
    {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->bus->type != BUS_TYPE_I2C)
    {
        return SENSOR_STATUS_COMM_ERROR;
    }

    i2c_result_t result =
        i2c_write_reg(
            device->bus->i2c_num,
            device->bus->device_addr,
            reg,
            data,
            len
        );

    return map_i2c_result(result);
}
