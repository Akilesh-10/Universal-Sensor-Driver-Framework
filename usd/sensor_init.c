#include <string.h>

#include "sensor_init.h"
#include "sensor_framework.h"
#include "bus_interface.h"
#include "i2c.h"

#include "bmp280.h"
#include "ina219.h"
#include "mpu6050.h"

static bus_interface_t s_bmp280_bus;
static bus_interface_t s_ina219_bus;
static bus_interface_t s_mpu6050_bus;

static bmp280_t s_bmp280;
static ina219_t s_ina219;
static mpu6050_t s_mpu6050;

static device_template_t s_bmp280_device;
static device_template_t s_ina219_device;
static device_template_t s_mpu6050_device;

static sensor_status_t bmp280_device_read(device_template_t *self, sensor_data_t *data)
{
    if (self == NULL || data == NULL || self->driver_data == NULL)
    {
        return SENSOR_STATUS_NOT_INITIALIZED;
    }

    bmp280_t *bmp = (bmp280_t *)self->driver_data;
    bmp280_data_t reading;

    if (bmp280_read_data(bmp, &reading) != BMP280_OK)
    {
        return SENSOR_STATUS_COMM_ERROR;
    }

    data->type = SENSOR_TYPE_TEMPERATURE;
    data->data.temperature = reading.temperature;

    return SENSOR_STATUS_OK;
}

static sensor_status_t bmp280_device_init(device_template_t *self)
{
    (void)self;
    return SENSOR_STATUS_OK;
}

static sensor_status_t ina219_device_read(device_template_t *self, sensor_data_t *data)
{
    if (self == NULL || data == NULL || self->driver_data == NULL)
    {
        return SENSOR_STATUS_NOT_INITIALIZED;
    }

    ina219_t *ina = (ina219_t *)self->driver_data;
    ina219_data_t reading;

    if (ina219_read_data(ina, &reading) != INA219_OK)
    {
        return SENSOR_STATUS_COMM_ERROR;
    }

    data->type = SENSOR_TYPE_CURRENT;
    data->data.current = reading.current_ma;

    return SENSOR_STATUS_OK;
}

static sensor_status_t ina219_device_init(device_template_t *self)
{
    (void)self;
    return SENSOR_STATUS_OK;
}

static sensor_status_t mpu6050_device_read(device_template_t *self, sensor_data_t *data)
{
    if (self == NULL || data == NULL || self->driver_data == NULL)
    {
        return SENSOR_STATUS_NOT_INITIALIZED;
    }

    mpu6050_t *mpu = (mpu6050_t *)self->driver_data;
    mpu6050_data_t reading;

    if (mpu6050_read_data(mpu, &reading) != MPU6050_OK)
    {
        return SENSOR_STATUS_COMM_ERROR;
    }

    data->type = SENSOR_TYPE_ACCELEROMETER;
    data->data.axes.x.axis = SENSOR_AXIS_X;
    data->data.axes.x.value = reading.accel_x_g;
    data->data.axes.y.axis = SENSOR_AXIS_Y;
    data->data.axes.y.value = reading.accel_y_g;
    data->data.axes.z.axis = SENSOR_AXIS_Z;
    data->data.axes.z.value = reading.accel_z_g;

    return SENSOR_STATUS_OK;
}

static sensor_status_t mpu6050_device_init(device_template_t *self)
{
    (void)self;
    return SENSOR_STATUS_OK;
}

sensor_init_result_t sensor_init_register_all(void)
{
    bool any_failed = false;

    memset(&s_bmp280_bus, 0, sizeof(s_bmp280_bus));
    s_bmp280_bus.type = BUS_TYPE_I2C;
    s_bmp280_bus.i2c_num = I2C_1;
    s_bmp280_bus.device_addr = BMP280_I2C_ADDRESS_LOW;

    if (bmp280_init(&s_bmp280, &s_bmp280_bus, BMP280_I2C_ADDRESS_LOW) == BMP280_OK)
    {
        memset(&s_bmp280_device, 0, sizeof(s_bmp280_device));
        s_bmp280_device.device_id = SENSOR_ID_BMP280;
        s_bmp280_device.device_type = SENSOR_TYPE_TEMPERATURE;
        strncpy(s_bmp280_device.name, "bmp280", sizeof(s_bmp280_device.name) - 1);
        s_bmp280_device.bus = &s_bmp280_bus;
        s_bmp280_device.state = DEVICE_STATE_READY;
        s_bmp280_device.driver_data = &s_bmp280;
        s_bmp280_device.init = bmp280_device_init;
        s_bmp280_device.read = bmp280_device_read;

        if (sensor_framework_register(&s_bmp280_device) != SENSOR_FRAMEWORK_OK)
        {
            any_failed = true;
        }
    }
    else
    {
        any_failed = true;
    }

    memset(&s_ina219_bus, 0, sizeof(s_ina219_bus));
    s_ina219_bus.type = BUS_TYPE_I2C;
    s_ina219_bus.i2c_num = I2C_1;
    s_ina219_bus.device_addr = INA219_I2C_ADDRESS_GND;

    if (ina219_init(&s_ina219, &s_ina219_bus, INA219_I2C_ADDRESS_GND) == INA219_OK)
    {
        memset(&s_ina219_device, 0, sizeof(s_ina219_device));
        s_ina219_device.device_id = SENSOR_ID_INA219;
        s_ina219_device.device_type = SENSOR_TYPE_CURRENT;
        strncpy(s_ina219_device.name, "ina219", sizeof(s_ina219_device.name) - 1);
        s_ina219_device.bus = &s_ina219_bus;
        s_ina219_device.state = DEVICE_STATE_READY;
        s_ina219_device.driver_data = &s_ina219;
        s_ina219_device.init = ina219_device_init;
        s_ina219_device.read = ina219_device_read;

        if (sensor_framework_register(&s_ina219_device) != SENSOR_FRAMEWORK_OK)
        {
            any_failed = true;
        }
    }
    else
    {
        any_failed = true;
    }

    memset(&s_mpu6050_bus, 0, sizeof(s_mpu6050_bus));
    s_mpu6050_bus.type = BUS_TYPE_I2C;
    s_mpu6050_bus.i2c_num = I2C_1;
    s_mpu6050_bus.device_addr = MPU6050_I2C_ADDRESS_AD0_LOW;

    if (mpu6050_init(&s_mpu6050, &s_mpu6050_bus, MPU6050_I2C_ADDRESS_AD0_LOW) == MPU6050_OK)
    {
        memset(&s_mpu6050_device, 0, sizeof(s_mpu6050_device));
        s_mpu6050_device.device_id = SENSOR_ID_MPU6050;
        s_mpu6050_device.device_type = SENSOR_TYPE_ACCELEROMETER;
        strncpy(s_mpu6050_device.name, "mpu6050", sizeof(s_mpu6050_device.name) - 1);
        s_mpu6050_device.bus = &s_mpu6050_bus;
        s_mpu6050_device.state = DEVICE_STATE_READY;
        s_mpu6050_device.driver_data = &s_mpu6050;
        s_mpu6050_device.init = mpu6050_device_init;
        s_mpu6050_device.read = mpu6050_device_read;

        if (sensor_framework_register(&s_mpu6050_device) != SENSOR_FRAMEWORK_OK)
        {
            any_failed = true;
        }
    }
    else
    {
        any_failed = true;
    }

    return any_failed ? SENSOR_INIT_PARTIAL : SENSOR_INIT_OK;
}
