#ifndef SENSOR_TYPES_H
#define SENSOR_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SENSOR_TYPE_UNKNOWN = 0,
    SENSOR_TYPE_TEMPERATURE,
    SENSOR_TYPE_PRESSURE,
    SENSOR_TYPE_HUMIDITY,
    SENSOR_TYPE_ACCELEROMETER,
    SENSOR_TYPE_GYROSCOPE,
    SENSOR_TYPE_MAGNETOMETER,
    SENSOR_TYPE_CURRENT,
    SENSOR_TYPE_VOLTAGE,
    SENSOR_TYPE_POWER,
    SENSOR_TYPE_LIGHT,
    SENSOR_TYPE_PROXIMITY,
    SENSOR_TYPE_GYROSCOPE_TEMP,
    SENSOR_TYPE_COMBINED
} sensor_type_t;

typedef enum {
    SENSOR_ID_INVALID = 0,
    SENSOR_ID_BMP280 = 0x01,
    SENSOR_ID_INA219 = 0x02,
    SENSOR_ID_MPU6050 = 0x03,
    SENSOR_ID_MAX = 0xFF
} sensor_id_t;

typedef enum {
    SENSOR_STATE_UNINITIALIZED = 0,
    SENSOR_STATE_INITIALIZING,
    SENSOR_STATE_READY,
    SENSOR_STATE_MEASURING,
    SENSOR_STATE_ERROR,
    SENSOR_STATE_SLEEP,
    SENSOR_STATE_OFFLINE
} sensor_state_t;

typedef enum {
    SENSOR_STATUS_OK = 0,
    SENSOR_STATUS_NOT_INITIALIZED,
    SENSOR_STATUS_NOT_READY,
    SENSOR_STATUS_COMM_ERROR,
    SENSOR_STATUS_CRC_ERROR,
    SENSOR_STATUS_INVALID_DATA,
    SENSOR_STATUS_TIMEOUT,
    SENSOR_STATUS_CONFIG_ERROR,
    SENSOR_STATUS_DEVICE_NOT_FOUND,
    SENSOR_STATUS_HARDWARE_ERROR
} sensor_status_t;

typedef enum {
    SENSOR_DATA_FORMAT_RAW = 0,
    SENSOR_DATA_FORMAT_SIGNED_INT16,
    SENSOR_DATA_FORMAT_SIGNED_INT32,
    SENSOR_DATA_FORMAT_FLOAT,
    SENSOR_DATA_FORMAT_DOUBLE
} sensor_data_format_t;

typedef enum {
    SENSOR_AXIS_NONE = 0,
    SENSOR_AXIS_X = 1,
    SENSOR_AXIS_Y = 2,
    SENSOR_AXIS_Z = 4,
    SENSOR_AXIS_ALL = 7
} sensor_axis_t;

typedef struct {
    sensor_axis_t axis;
    float value;
    sensor_data_format_t format;
} sensor_axis_data_t;

typedef struct {
    sensor_axis_data_t x;
    sensor_axis_data_t y;
    sensor_axis_data_t z;
} sensor_axes_data_t;

typedef struct {
    sensor_id_t sensor_id;
    sensor_type_t type;
    uint32_t timestamp_ms;

    union {
        float temperature;
        float pressure;
        float humidity;
        float voltage;
        float current;
        float power;
        sensor_axes_data_t axes;
        float raw_value;
    } data;

    sensor_status_t status;
    bool valid;
} sensor_data_t;

typedef struct {
    uint32_t sample_rate_hz;
    uint16_t resolution;
    bool enable_filter;
    uint8_t filter_coeff;
    bool enable_self_test;
    uint8_t gain;
    uint8_t vref_mv;
} sensor_config_t;

typedef struct {
    sensor_type_t type;
    sensor_id_t id;
    char name[32];
    float min_value;
    float max_value;
    float resolution;
    float accuracy_typical;
    sensor_data_format_t data_format;
    bool has_registers;
    bool supports_sleep;
    bool supports_one_shot;
    uint32_t max_sample_rate_hz;
    uint8_t register_address_size;
} sensor_capability_t;

#ifdef __cplusplus
}
#endif

#endif
