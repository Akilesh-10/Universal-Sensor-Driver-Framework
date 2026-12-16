#ifndef SENSOR_HEALTH_H
#define SENSOR_HEALTH_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"
#include "sensor_registry.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SENSOR_HEALTH_OK = 0,
    SENSOR_HEALTH_DEGRADED,
    SENSOR_HEALTH_FAILED,
    SENSOR_HEALTH_UNKNOWN
} sensor_health_state_t;

typedef struct {
    uint32_t total_reads;
    uint32_t successful_reads;
    uint32_t failed_reads;
    uint32_t consecutive_failures;
    uint32_t communication_errors;
    uint32_t timeout_errors;
    uint32_t last_success_time;
    uint32_t last_failure_time;
    sensor_health_state_t health_state;
} sensor_health_stats_t;

void sensor_health_init(void);
void sensor_health_record_success(sensor_id_t id);
void sensor_health_record_failure(sensor_id_t id, sensor_status_t error_type);
const sensor_health_stats_t* sensor_health_get_stats(sensor_id_t id);
sensor_health_state_t sensor_health_get_state(sensor_id_t id);
bool sensor_health_needs_reset(sensor_id_t id);
void sensor_health_reset_stats(sensor_id_t id);
const char* sensor_health_state_string(sensor_health_state_t state);

#ifdef __cplusplus
}
#endif

#endif
