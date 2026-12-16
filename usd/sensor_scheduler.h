#ifndef SENSOR_SCHEDULER_H
#define SENSOR_SCHEDULER_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"
#include "sensor_registry.h"
#include "sensor_filters.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SENSOR_SCHEDULER_OK = 0,
    SENSOR_SCHEDULER_ERROR_NULL,
    SENSOR_SCHEDULER_ERROR_NOT_INITIALIZED,
    SENSOR_SCHEDULER_ERROR_INVALID_PARAM,
    SENSOR_SCHEDULER_ERROR_FULL,
    SENSOR_SCHEDULER_ERROR_NOT_FOUND
} sensor_scheduler_result_t;

typedef struct {
    sensor_id_t id;
    uint32_t period_ms;
    uint32_t next_due_ms;
    bool enabled;
    uint32_t last_exec_ms;
    uint32_t execution_count;
    uint32_t miss_count;
    sensor_filter_state_t filter;
} scheduled_sensor_t;

typedef struct {
    uint32_t total_sensors;
    uint32_t enabled_sensors;
    uint32_t total_executions;
    uint32_t missed_executions;
} sensor_scheduler_stats_t;

sensor_scheduler_result_t sensor_scheduler_init(void);
sensor_scheduler_result_t sensor_scheduler_deinit(void);

sensor_scheduler_result_t sensor_scheduler_add(
    sensor_id_t id,
    uint32_t period_ms,
    const sensor_filter_config_t *filter_config);

sensor_scheduler_result_t sensor_scheduler_remove(sensor_id_t id);
sensor_scheduler_result_t sensor_scheduler_enable(sensor_id_t id, bool enable);
scheduled_sensor_t *sensor_scheduler_get_next_due(sensor_id_t *id);
void sensor_scheduler_update_schedule(sensor_id_t id);
void sensor_scheduler_get_stats(sensor_scheduler_stats_t *stats);
sensor_filter_state_t *sensor_scheduler_get_filter(sensor_id_t id);
sensor_scheduler_result_t sensor_scheduler_reset(void);
uint32_t sensor_scheduler_get_current_time(void);

#ifdef __cplusplus
}
#endif

#endif
