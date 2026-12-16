#include "app_sensors.h"
#include "sensor_task.h"
#include "sensor_health.h"
#include "data_logger.h"

#include "bus_i2c.h"
#include "device_template.h"
#include "uart.h"

#include <string.h>
#include <stdio.h>

static bool app_sensors_initialized = false;

static device_template_t bmp280_device;
static device_template_t ina219_device;
static device_template_t mpu6050_device;

typedef struct {
    uint16_t dig_T1;
    int16_t dig_T2;
    int16_t dig_T3;

    uint16_t dig_P1;
    int16_t dig_P2;
    int16_t dig_P3;
    int16_t dig_P4;
    int16_t dig_P5;
    int16_t dig_P6;
    int16_t dig_P7;
    int16_t dig_P8;
    int16_t dig_P9;
} bmp280_calibration_t;

static bmp280_calibration_t bmp280_calib;
static int32_t bmp280_t_fine;

static bus_interface_t *bmp280_bus;
static bus_interface_t *ina219_bus;
static bus_interface_t *mpu6050_bus;

static sensor_status_t bmp280_read_raw(
    device_template_t *device,
    int32_t *raw_temperature,
    int32_t *raw_pressure)
{
    uint8_t raw[6];

    if (raw_temperature == NULL ||
        raw_pressure == NULL) {
        return SENSOR_STATUS_INVALID_DATA;
    }

    sensor_status_t status =
        device_read_registers(
            device,
            0xF7U,
            raw,
            6U
        );

    if (status != SENSOR_STATUS_OK) {
        return status;
    }

    *raw_pressure =
        ((int32_t)raw[0] << 12) |
        ((int32_t)raw[1] << 4) |
        ((int32_t)raw[2] >> 4);

    *raw_temperature =
        ((int32_t)raw[3] << 12) |
        ((int32_t)raw[4] << 4) |
        ((int32_t)raw[5] >> 4);

    return SENSOR_STATUS_OK;
}

static int32_t bmp280_compensate_temperature(int32_t adc_T)
{
    int32_t var1;
    int32_t var2;
    int32_t T;

    var1 =
        ((((adc_T >> 3) -
            ((int32_t)bmp280_calib.dig_T1 << 1)))
         * (int32_t)bmp280_calib.dig_T2) >> 11;

    var2 =
        (((((adc_T >> 4) -
            (int32_t)bmp280_calib.dig_T1) *
           ((adc_T >> 4) -
            (int32_t)bmp280_calib.dig_T1)) >> 12) *
         (int32_t)bmp280_calib.dig_T3) >> 14;

    bmp280_t_fine = var1 + var2;

    T = (bmp280_t_fine * 5 + 128) >> 8;

    return T;
}

static uint32_t bmp280_compensate_pressure(int32_t adc_P)
{
    int64_t var1;
    int64_t var2;
    int64_t p;

    var1 = ((int64_t)bmp280_t_fine) - 128000;

    var2 = var1 * var1 *
           (int64_t)bmp280_calib.dig_P6;

    var2 = var2 +
           ((var1 *
             (int64_t)bmp280_calib.dig_P5) << 17);

    var2 = var2 +
           (((int64_t)bmp280_calib.dig_P4) << 35);

    var1 =
        ((var1 * var1 *
          (int64_t)bmp280_calib.dig_P3) >> 8) +
        ((var1 *
          (int64_t)bmp280_calib.dig_P2) << 12);

    var1 =
        (((((int64_t)1) << 47) + var1) *
         (int64_t)bmp280_calib.dig_P1) >> 33;

    if (var1 == 0) {
        return 0U;
    }

    p = 1048576 - adc_P;

    p = (((p << 31) - var2) * 3125) / var1;

    var1 =
        ((int64_t)bmp280_calib.dig_P9 *
         (p >> 13) *
         (p >> 13)) >> 25;

    var2 =
        ((int64_t)bmp280_calib.dig_P8 *
         p) >> 19;

    p =
        ((p + var1 + var2) >> 8) +
        ((int64_t)bmp280_calib.dig_P7 << 4);

    return (uint32_t)(p / 256);
}

static sensor_status_t bmp280_read(
    device_template_t *device,
    sensor_data_t *data)
{
    int32_t raw_temperature;
    int32_t raw_pressure;

    sensor_status_t status =
        bmp280_read_raw(
            device,
            &raw_temperature,
            &raw_pressure
        );

    if (status != SENSOR_STATUS_OK) {
        return status;
    }

    int32_t temperature_x100 =
        bmp280_compensate_temperature(raw_temperature);

    uint32_t pressure_pa =
        bmp280_compensate_pressure(raw_pressure);

    char msg[96];

    snprintf(
        msg,
        sizeof(msg),
        "BMP280:\r\n"
        "  Temperature: %ld.%02ld C\r\n"
        "  Pressure: %lu Pa\r\n",
        (long)(temperature_x100 / 100),
        (long)(temperature_x100 < 0
            ? -(temperature_x100 % 100)
            : (temperature_x100 % 100)),
        (unsigned long)pressure_pa
    );

    uart_puts(UART_3, msg);

    data->sensor_id = SENSOR_ID_BMP280;
    data->type = SENSOR_TYPE_COMBINED;
    data->timestamp_ms = 0U;
    data->data.raw_value = 0.0f;
    data->status = SENSOR_STATUS_OK;
    data->valid = true;

    return SENSOR_STATUS_OK;
}

static sensor_status_t ina219_read(
    device_template_t *device,
    sensor_data_t *data)
{
    uint8_t msb = 0U;
    uint8_t lsb = 0U;

    sensor_status_t status;

    status = device_read_register(
        device,
        0x02U,
        &msb
    );

    if (status != SENSOR_STATUS_OK) {
        return status;
    }

    status = device_read_register(
        device,
        0x03U,
        &lsb
    );

    if (status != SENSOR_STATUS_OK) {
        return status;
    }

    char debug_msg[64];

    snprintf(
        debug_msg,
        sizeof(debug_msg),
        "[INA219 DEBUG] MSB=%02X LSB=%02X\r\n",
        msb,
        lsb
    );

    uart_puts(UART_3, debug_msg);

    uint16_t bus_raw =
        ((uint16_t)msb << 8U) |
        lsb;

    float voltage =
        (float)((bus_raw >> 3U) & 0x1FFFU) * 0.004f;

    data->sensor_id = SENSOR_ID_INA219;
    data->type = SENSOR_TYPE_VOLTAGE;
    data->timestamp_ms = 0U;
    data->data.voltage = voltage;
    data->status = SENSOR_STATUS_OK;
    data->valid = true;

    return SENSOR_STATUS_OK;
}

static sensor_status_t mpu6050_read(
    device_template_t *device,
    sensor_data_t *data)
{
    uint8_t chip_id = 0U;

    sensor_status_t status =
        device_read_register(
            device,
            0x75U,
            &chip_id
        );

    if (status != SENSOR_STATUS_OK) {
        return status;
    }

    if (chip_id != 0x68U) {
        return SENSOR_STATUS_DEVICE_NOT_FOUND;
    }

    uint8_t raw[6];

    status = device_read_registers(
        device,
        0x3BU,
        raw,
        6U
    );

    if (status != SENSOR_STATUS_OK) {
        return status;
    }

    for (uint32_t i = 0U; i < 6U; i++) {
        char msg[16];

        snprintf(
            msg,
            sizeof(msg),
            "%02X ",
            raw[i]
        );

        uart_puts(UART_3, msg);
    }

    int16_t ax =
        (int16_t)(((uint16_t)raw[0] << 8U) | raw[1]);

    int16_t ay =
        (int16_t)(((uint16_t)raw[2] << 8U) | raw[3]);

    int16_t az =
        (int16_t)(((uint16_t)raw[4] << 8U) | raw[5]);

    data->sensor_id = SENSOR_ID_MPU6050;
    data->type = SENSOR_TYPE_ACCELEROMETER;
    data->timestamp_ms = 0U;

    data->data.axes.x.axis = SENSOR_AXIS_X;
    data->data.axes.y.axis = SENSOR_AXIS_Y;
    data->data.axes.z.axis = SENSOR_AXIS_Z;

    data->data.axes.x.value = (float)ax / 16384.0f;
    data->data.axes.y.value = (float)ay / 16384.0f;
    data->data.axes.z.value = (float)az / 16384.0f;

    data->data.axes.x.format = SENSOR_DATA_FORMAT_FLOAT;
    data->data.axes.y.format = SENSOR_DATA_FORMAT_FLOAT;
    data->data.axes.z.format = SENSOR_DATA_FORMAT_FLOAT;

    data->status = SENSOR_STATUS_OK;
    data->valid = true;

    return SENSOR_STATUS_OK;
}

static sensor_status_t bmp280_read_calibration(
    device_template_t *device)
{
    uint8_t calib[24];

    sensor_status_t status =
        device_read_registers(
            device,
            0x88U,
            calib,
            24U
        );

    if (status != SENSOR_STATUS_OK) {
        return status;
    }

    bmp280_calib.dig_T1 =
        (uint16_t)calib[0] |
        ((uint16_t)calib[1] << 8U);

    bmp280_calib.dig_T2 =
        (int16_t)((uint16_t)calib[2] |
        ((uint16_t)calib[3] << 8U));

    bmp280_calib.dig_T3 =
        (int16_t)((uint16_t)calib[4] |
        ((uint16_t)calib[5] << 8U));

    bmp280_calib.dig_P1 =
        (uint16_t)calib[6] |
        ((uint16_t)calib[7] << 8U);

    bmp280_calib.dig_P2 =
        (int16_t)((uint16_t)calib[8] |
        ((uint16_t)calib[9] << 8U));

    bmp280_calib.dig_P3 =
        (int16_t)((uint16_t)calib[10] |
        ((uint16_t)calib[11] << 8U));

    bmp280_calib.dig_P4 =
        (int16_t)((uint16_t)calib[12] |
        ((uint16_t)calib[13] << 8U));

    bmp280_calib.dig_P5 =
        (int16_t)((uint16_t)calib[14] |
        ((uint16_t)calib[15] << 8U));

    bmp280_calib.dig_P6 =
        (int16_t)((uint16_t)calib[16] |
        ((uint16_t)calib[17] << 8U));

    bmp280_calib.dig_P7 =
        (int16_t)((uint16_t)calib[18] |
        ((uint16_t)calib[19] << 8U));

    bmp280_calib.dig_P8 =
        (int16_t)((uint16_t)calib[20] |
        ((uint16_t)calib[21] << 8U));

    bmp280_calib.dig_P9 =
        (int16_t)((uint16_t)calib[22] |
        ((uint16_t)calib[23] << 8U));

    return SENSOR_STATUS_OK;
}

static sensor_status_t sensor_device_init(
    device_template_t *device)
{
    if (device == NULL) {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->device_id == SENSOR_ID_BMP280) {
        uint8_t id;

        if (device_read_register(device, 0xD0U, &id) != SENSOR_STATUS_OK) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }

        if (id != 0x58U) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }

        if (device_write_register(device, 0xF4U, 0x27U) != SENSOR_STATUS_OK) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }

        if (device_write_register(device, 0xF5U, 0x00U) != SENSOR_STATUS_OK) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }

        if (bmp280_read_calibration(device) != SENSOR_STATUS_OK) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }
    }
    else if (device->device_id == SENSOR_ID_INA219) {
        uint8_t config[2] = {0U, 0U};

        if (device_read_registers(device, 0x00U, config, 2U) != SENSOR_STATUS_OK) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }

        uint16_t config_value =
            ((uint16_t)config[0] << 8U) |
            config[1];

        if (config_value == 0x0000U ||
            config_value == 0xFFFFU) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }
    }
    else if (device->device_id == SENSOR_ID_MPU6050) {
        uint8_t id;

        if (device_read_register(device, 0x75U, &id) != SENSOR_STATUS_OK) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }

        if (id != 0x68U) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }

        if (device_write_register(device, 0x6BU, 0x00U) != SENSOR_STATUS_OK) {
            return SENSOR_STATUS_DEVICE_NOT_FOUND;
        }
    }

    device->state = DEVICE_STATE_READY;

    return SENSOR_STATUS_OK;
}

static sensor_status_t sensor_device_reset(
    device_template_t *device)
{
    if (device == NULL) {
        return SENSOR_STATUS_INVALID_DATA;
    }

    if (device->device_id == SENSOR_ID_MPU6050) {
        return device_write_register(
            device,
            0x6BU,
            0x80U
        );
    }

    return SENSOR_STATUS_OK;
}

static void debug_scan_ina219_addresses(void)
{
    char msg[64];

    uart_puts(
        UART_3,
        "\r\n[INA219 SCAN] Checking addresses 0x40-0x4F...\r\n"
    );

    for (uint16_t address = 0x40U;
         address <= 0x4FU;
         address++) {
        i2c_result_t result =
            i2c_device_ready(
                I2C_1,
                address,
                1U
            );

        if (result == I2C_OK) {
            snprintf(
                msg,
                sizeof(msg),
                "[INA219 SCAN] FOUND 0x%02X\r\n",
                address
            );

            uart_puts(UART_3, msg);
        }
    }

    uart_puts(
        UART_3,
        "[INA219 SCAN] Complete\r\n"
    );
}

static app_sensors_result_t register_sensors(void)
{
    bmp280_bus = bus_i2c_init(I2C_1, 0x76U);
    ina219_bus = bus_i2c_init(I2C_1, 0x40U);
    mpu6050_bus = bus_i2c_init(I2C_1, 0x68U);

    if (bmp280_bus == NULL ||
        ina219_bus == NULL ||
        mpu6050_bus == NULL) {
        return APP_SENSORS_ERROR_INIT_FAILED;
    }

    memset(&bmp280_device, 0, sizeof(bmp280_device));
    bmp280_device.device_id = SENSOR_ID_BMP280;
    bmp280_device.device_type = SENSOR_TYPE_COMBINED;
    strcpy(bmp280_device.name, "BMP280");
    bmp280_device.bus = bmp280_bus;
    bmp280_device.state = DEVICE_STATE_READY;
    bmp280_device.init = sensor_device_init;
    bmp280_device.read = bmp280_read;
    bmp280_device.reset = sensor_device_reset;

    memset(&ina219_device, 0, sizeof(ina219_device));
    ina219_device.device_id = SENSOR_ID_INA219;
    ina219_device.device_type = SENSOR_TYPE_COMBINED;
    strcpy(ina219_device.name, "INA219");
    ina219_device.bus = ina219_bus;
    ina219_device.state = DEVICE_STATE_READY;
    ina219_device.init = sensor_device_init;
    ina219_device.read = ina219_read;
    ina219_device.reset = sensor_device_reset;

    memset(&mpu6050_device, 0, sizeof(mpu6050_device));
    mpu6050_device.device_id = SENSOR_ID_MPU6050;
    mpu6050_device.device_type = SENSOR_TYPE_ACCELEROMETER;
    strcpy(mpu6050_device.name, "MPU6050");
    mpu6050_device.bus = mpu6050_bus;
    mpu6050_device.state = DEVICE_STATE_READY;
    mpu6050_device.init = sensor_device_init;
    mpu6050_device.read = mpu6050_read;
    mpu6050_device.reset = sensor_device_reset;

    if (sensor_framework_register(&bmp280_device) != SENSOR_FRAMEWORK_OK) {
        return APP_SENSORS_ERROR_INIT_FAILED;
    }

    if (sensor_framework_register(&ina219_device) != SENSOR_FRAMEWORK_OK) {
        return APP_SENSORS_ERROR_INIT_FAILED;
    }

    if (sensor_framework_register(&mpu6050_device) != SENSOR_FRAMEWORK_OK) {
        return APP_SENSORS_ERROR_INIT_FAILED;
    }

    return APP_SENSORS_OK;
}

app_sensors_result_t app_sensors_init(void)
{
    uart_puts(UART_3, "  [8.1] sensor_framework_init...\r\n");
    if (sensor_framework_init() != SENSOR_FRAMEWORK_OK) {
        return APP_SENSORS_ERROR_INIT_FAILED;
    }

    uart_puts(UART_3, "  [8.2] register_sensors...\r\n");
    if (register_sensors() != APP_SENSORS_OK) {
        return APP_SENSORS_ERROR_INIT_FAILED;
    }

    uart_puts(UART_3, "  [8.3] sensor_framework_initialize_all...\r\n");
    if (sensor_framework_initialize_all() != SENSOR_FRAMEWORK_OK) {
        return APP_SENSORS_ERROR_INIT_FAILED;
    }

    uart_puts(UART_3, "  [8.4] sensor_scheduler_init...\r\n");
    if (sensor_scheduler_init() != SENSOR_SCHEDULER_OK) {
        return APP_SENSORS_ERROR_INIT_FAILED;
    }

    uart_puts(UART_3, "  [8.5] sensor_health_init...\r\n");
    sensor_health_init();

    app_sensors_initialized = true;
    return APP_SENSORS_OK;
}

app_sensors_result_t app_sensors_deinit(void)
{
    if (!app_sensors_initialized) {
        return APP_SENSORS_ERROR_NOT_INITIALIZED;
    }

    sensor_framework_deinit();
    sensor_scheduler_deinit();

    app_sensors_initialized = false;

    return APP_SENSORS_OK;
}

void app_sensors_process(void)
{
    if (!app_sensors_initialized) {
        return;
    }

    sensor_id_t id;

    scheduled_sensor_t *scheduled =
        sensor_scheduler_get_next_due(&id);

    if (scheduled == NULL ||
        id == SENSOR_ID_INVALID) {
        return;
    }

    sensor_data_t data;

    if (sensor_framework_read(id, &data) == SENSOR_FRAMEWORK_OK) {
        data_logger_log_measurement(&data);
    }

    sensor_scheduler_update_schedule(id);
}

app_sensors_result_t app_sensors_read(
    sensor_id_t id,
    sensor_data_t *data)
{
    if (!app_sensors_initialized) {
        return APP_SENSORS_ERROR_NOT_INITIALIZED;
    }

    if (data == NULL ||
        id == SENSOR_ID_INVALID) {
        return APP_SENSORS_ERROR_INVALID_PARAM;
    }

    if (sensor_framework_read(id, data) != SENSOR_FRAMEWORK_OK) {
        return APP_SENSORS_ERROR_SENSOR_NOT_FOUND;
    }

    return APP_SENSORS_OK;
}

app_sensors_result_t app_sensors_read_all(
    sensor_data_t *data,
    uint32_t max_count,
    uint32_t *out_count)
{
    if (!app_sensors_initialized) {
        return APP_SENSORS_ERROR_NOT_INITIALIZED;
    }

    if (data == NULL ||
        out_count == NULL ||
        max_count == 0U) {
        return APP_SENSORS_ERROR_INVALID_PARAM;
    }

    sensor_framework_read_all(
        data,
        max_count,
        out_count
    );

    return APP_SENSORS_OK;
}

const char *app_sensors_get_status(sensor_id_t id)
{
    if (!app_sensors_initialized) {
        return "UNKNOWN";
    }

    if (!sensor_registry_exists(id)) {
        return "NOT_FOUND";
    }

    switch (sensor_framework_get_state(id)) {
        case SENSOR_STATE_READY:
            return "READY";

        case SENSOR_STATE_MEASURING:
            return "ACTIVE";

        case SENSOR_STATE_ERROR:
            return "ERROR";

        case SENSOR_STATE_UNINITIALIZED:
            return "NOT_FOUND";

        default:
            return "UNKNOWN";
    }
}

void app_sensors_format_reading(
    sensor_id_t id,
    char *buffer,
    uint32_t buffer_size)
{
    if (buffer == NULL ||
        buffer_size == 0U) {
        return;
    }

    sensor_data_t data;

    if (app_sensors_read(id, &data) != APP_SENSORS_OK) {
        snprintf(
            buffer,
            buffer_size,
            "SENSOR READ FAILED\r\n"
        );
        return;
    }

    switch (id) {
        case SENSOR_ID_BMP280:
            snprintf(
                buffer,
                buffer_size,
                "BMP280 detected\r\n"
            );
            break;

        case SENSOR_ID_INA219:
            snprintf(
                buffer,
                buffer_size,
                "INA219:\r\n"
                "Voltage: %.3f V\r\n",
                data.data.voltage
            );
            break;

        case SENSOR_ID_MPU6050:
            snprintf(
                buffer,
                buffer_size,
                "MPU6050:\r\n"
                "X: %.2f g\r\n"
                "Y: %.2f g\r\n"
                "Z: %.2f g\r\n",
                data.data.axes.x.value,
                data.data.axes.y.value,
                data.data.axes.z.value
            );
            break;

        default:
            snprintf(
                buffer,
                buffer_size,
                "Sensor read OK\r\n"
            );
            break;
    }
}

bool app_sensors_needs_reset(sensor_id_t id)
{
    if (!app_sensors_initialized) {
        return false;
    }

    return sensor_health_needs_reset(id);
}
