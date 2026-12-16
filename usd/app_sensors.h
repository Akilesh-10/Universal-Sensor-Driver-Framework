#ifndef APP_SENSORS_H
#define APP_SENSORS_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_registry.h"
#include "sensor_framework.h"
#include "sensor_scheduler.h"
#include "sensor_health.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_SENSORS_OK = 0,
    APP_SENSORS_ERROR_NOT_INITIALIZED,
    APP_SENSORS_ERROR_INVALID_PARAM,
    APP_SENSORS_ERROR_INIT_FAILED,
    APP_SENSORS_ERROR_SENSOR_NOT_FOUND
} app_sensors_result_t;

app_sensors_result_t app_sensors_init(void);
app_sensors_result_t app_sensors_deinit(void);

void app_sensors_process(void);

app_sensors_result_t app_sensors_read(sensor_id_t id, sensor_data_t *data);

app_sensors_result_t app_sensors_read_all(
    sensor_data_t *data,
    uint32_t max_count,
    uint32_t *out_count
);

const char *app_sensors_get_status(sensor_id_t id);

void app_sensors_format_reading(
    sensor_id_t id,
    char *buffer,
    uint32_t buffer_size
);

bool app_sensors_needs_reset(sensor_id_t id);

#ifdef __cplusplus
}
#endif

#endif
