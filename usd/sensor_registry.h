#ifndef SENSOR_REGISTRY_H
#define SENSOR_REGISTRY_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"
#include "device_template.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SENSOR_REGISTRY_MAX_SENSORS 16U

typedef enum
{
    SENSOR_REGISTRY_OK = 0,
    SENSOR_REGISTRY_ERROR_NULL,
    SENSOR_REGISTRY_ERROR_FULL,
    SENSOR_REGISTRY_ERROR_DUPLICATE,
    SENSOR_REGISTRY_ERROR_NOT_FOUND,
    SENSOR_REGISTRY_ERROR_INVALID_PARAM
} sensor_registry_result_t;

typedef struct
{
    sensor_id_t id;
    sensor_type_t type;
    device_template_t *device;
    bool active;
} sensor_registry_entry_t;

typedef struct
{
    uint32_t total_count;
    uint32_t active_count;
    uint32_t inactive_count;
} sensor_registry_stats_t;

sensor_registry_result_t sensor_registry_init(void);

sensor_registry_result_t sensor_registry_add(
    device_template_t *device);

sensor_registry_result_t sensor_registry_remove(
    sensor_id_t id);

device_template_t *sensor_registry_lookup(
    sensor_id_t id);

device_template_t *sensor_registry_lookup_by_type(
    sensor_type_t type);

device_template_t *sensor_registry_get_at(
    uint32_t index);

uint32_t sensor_registry_count(void);

void sensor_registry_get_stats(
    sensor_registry_stats_t *stats);

sensor_registry_result_t sensor_registry_clear(void);

bool sensor_registry_exists(
    sensor_id_t id);

sensor_registry_result_t sensor_registry_set_active(
    sensor_id_t id,
    bool enable);

#ifdef __cplusplus
}
#endif

#endif
