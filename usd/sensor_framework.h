#ifndef SENSOR_FRAMEWORK_H
#define SENSOR_FRAMEWORK_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"
#include "sensor_registry.h"
#include "sensor_health.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SENSOR_FRAMEWORK_OK = 0,
    SENSOR_FRAMEWORK_ERROR_NULL,
    SENSOR_FRAMEWORK_ERROR_INVALID_PARAM,
    SENSOR_FRAMEWORK_ERROR_NOT_INITIALIZED,
    SENSOR_FRAMEWORK_ERROR_INIT_FAILED,
    SENSOR_FRAMEWORK_ERROR_READ_FAILED,
    SENSOR_FRAMEWORK_ERROR_SENSOR_NOT_FOUND,
    SENSOR_FRAMEWORK_ERROR_TIMEOUT
} sensor_framework_result_t;

typedef void* sensor_handle_t;

typedef struct {
    uint32_t total_sensors;
    uint32_t initialized_sensors;
    uint32_t active_sensors;
    uint32_t failed_sensors;
    uint32_t total_operations;
    uint32_t successful_reads;
    uint32_t failed_reads;
} sensor_framework_stats_t;

sensor_framework_result_t sensor_framework_init(void);
sensor_framework_result_t sensor_framework_deinit(void);
sensor_framework_result_t sensor_framework_register(device_template_t *device);
sensor_framework_result_t sensor_framework_unregister(sensor_id_t id);
sensor_framework_result_t sensor_framework_initialize_all(void);
sensor_framework_result_t sensor_framework_read(sensor_id_t id, sensor_data_t *data);
sensor_framework_result_t sensor_framework_read_all(sensor_data_t *data, uint32_t max_count,
                                                    uint32_t *out_count);
sensor_handle_t sensor_framework_get_handle(sensor_id_t id);
sensor_state_t sensor_framework_get_state(sensor_id_t id);
sensor_framework_result_t sensor_framework_get_health(sensor_id_t id,
                                                       sensor_health_state_t *health);
sensor_framework_result_t sensor_framework_enable(sensor_id_t id, bool enable);
sensor_framework_result_t sensor_framework_reset(sensor_id_t id);
void sensor_framework_get_stats(sensor_framework_stats_t *stats);
device_state_t sensor_framework_get_device_state(sensor_id_t id);

#ifdef __cplusplus
}
#endif

#endif
