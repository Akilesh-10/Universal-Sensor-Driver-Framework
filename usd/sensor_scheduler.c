#include "sensor_scheduler.h"
#include "systick.h"
#include <string.h>

#define MAX_SCHEDULED_SENSORS 16

static scheduled_sensor_t scheduled_sensors[MAX_SCHEDULED_SENSORS];
static uint32_t scheduled_count = 0;
static bool scheduler_initialized = false;
static uint32_t total_executions = 0;
static uint32_t missed_executions = 0;

static int find_scheduled_sensor(sensor_id_t id)
{
    for (uint32_t i = 0; i < scheduled_count; i++) {
        if (scheduled_sensors[i].id == id) {
            return (int)i;
        }
    }
    return -1;
}

sensor_scheduler_result_t sensor_scheduler_init(void)
{
    memset(scheduled_sensors, 0, sizeof(scheduled_sensors));
    scheduled_count = 0;
    total_executions = 0;
    missed_executions = 0;
    scheduler_initialized = true;

    return SENSOR_SCHEDULER_OK;
}

sensor_scheduler_result_t sensor_scheduler_deinit(void)
{
    if (!scheduler_initialized) {
        return SENSOR_SCHEDULER_ERROR_NOT_INITIALIZED;
    }

    memset(scheduled_sensors, 0, sizeof(scheduled_sensors));
    scheduled_count = 0;
    scheduler_initialized = false;

    return SENSOR_SCHEDULER_OK;
}

sensor_scheduler_result_t sensor_scheduler_add(
    sensor_id_t id,
    uint32_t period_ms,
    const sensor_filter_config_t *filter_config)
{
    if (!scheduler_initialized) {
        return SENSOR_SCHEDULER_ERROR_NOT_INITIALIZED;
    }

    if (period_ms == 0) {
        return SENSOR_SCHEDULER_ERROR_INVALID_PARAM;
    }

    int idx = find_scheduled_sensor(id);
    if (idx >= 0) {
        scheduled_sensors[idx].period_ms = period_ms;
        scheduled_sensors[idx].enabled = true;

        if (filter_config != NULL) {
            filter_init(&scheduled_sensors[idx].filter, filter_config);
        }

        return SENSOR_SCHEDULER_OK;
    }

    if (scheduled_count >= MAX_SCHEDULED_SENSORS) {
        return SENSOR_SCHEDULER_ERROR_FULL;
    }

    scheduled_sensor_t *entry = &scheduled_sensors[scheduled_count];
    entry->id = id;
    entry->period_ms = period_ms;
    entry->next_due_ms = systick_get_ms() + period_ms;
    entry->enabled = true;
    entry->last_exec_ms = 0;
    entry->execution_count = 0;
    entry->miss_count = 0;

    if (filter_config != NULL) {
        filter_init(&entry->filter, filter_config);
    } else {
        entry->filter.type = FILTER_TYPE_NONE;
        entry->filter.initialized = true;
    }

    scheduled_count++;

    return SENSOR_SCHEDULER_OK;
}

sensor_scheduler_result_t sensor_scheduler_remove(sensor_id_t id)
{
    if (!scheduler_initialized) {
        return SENSOR_SCHEDULER_ERROR_NOT_INITIALIZED;
    }

    int idx = find_scheduled_sensor(id);
    if (idx < 0) {
        return SENSOR_SCHEDULER_ERROR_NOT_FOUND;
    }

    for (uint32_t i = (uint32_t)idx; i < scheduled_count - 1; i++) {
        scheduled_sensors[i] = scheduled_sensors[i + 1];
    }

    scheduled_count--;
    memset(&scheduled_sensors[scheduled_count], 0, sizeof(scheduled_sensor_t));

    return SENSOR_SCHEDULER_OK;
}

sensor_scheduler_result_t sensor_scheduler_enable(sensor_id_t id, bool enable)
{
    if (!scheduler_initialized) {
        return SENSOR_SCHEDULER_ERROR_NOT_INITIALIZED;
    }

    int idx = find_scheduled_sensor(id);
    if (idx < 0) {
        return SENSOR_SCHEDULER_ERROR_NOT_FOUND;
    }

    scheduled_sensors[idx].enabled = enable;

    return SENSOR_SCHEDULER_OK;
}

scheduled_sensor_t *sensor_scheduler_get_next_due(sensor_id_t *id)
{
    if (!scheduler_initialized) {
        return NULL;
    }

    uint32_t current_time = systick_get_ms();
    scheduled_sensor_t *next_due = NULL;
    uint32_t earliest_time = UINT32_MAX;

    for (uint32_t i = 0; i < scheduled_count; i++) {
        if (scheduled_sensors[i].enabled) {
            if (current_time >= scheduled_sensors[i].next_due_ms) {
                if (id != NULL) {
                    *id = scheduled_sensors[i].id;
                }
                return &scheduled_sensors[i];
            }

            if (scheduled_sensors[i].next_due_ms < earliest_time) {
                earliest_time = scheduled_sensors[i].next_due_ms;
                next_due = &scheduled_sensors[i];
            }
        }
    }

    if (id != NULL && next_due != NULL) {
        *id = next_due->id;
    }

    return NULL;
}

void sensor_scheduler_update_schedule(sensor_id_t id)
{
    if (!scheduler_initialized) {
        return;
    }

    int idx = find_scheduled_sensor(id);
    if (idx < 0) {
        return;
    }

    scheduled_sensor_t *entry = &scheduled_sensors[idx];
    uint32_t current_time = systick_get_ms();

    if (current_time > entry->next_due_ms + entry->period_ms) {
        entry->miss_count++;
        missed_executions++;
    }

    entry->next_due_ms = current_time + entry->period_ms;
    entry->last_exec_ms = current_time;
    entry->execution_count++;
    total_executions++;
}

void sensor_scheduler_get_stats(sensor_scheduler_stats_t *stats)
{
    if (stats == NULL) {
        return;
    }

    stats->total_sensors = scheduled_count;
    stats->enabled_sensors = 0;
    stats->total_executions = total_executions;
    stats->missed_executions = missed_executions;

    for (uint32_t i = 0; i < scheduled_count; i++) {
        if (scheduled_sensors[i].enabled) {
            stats->enabled_sensors++;
        }
    }
}

sensor_filter_state_t *sensor_scheduler_get_filter(sensor_id_t id)
{
    if (!scheduler_initialized) {
        return NULL;
    }

    int idx = find_scheduled_sensor(id);
    if (idx < 0) {
        return NULL;
    }

    return &scheduled_sensors[idx].filter;
}

sensor_scheduler_result_t sensor_scheduler_reset(void)
{
    if (!scheduler_initialized) {
        return SENSOR_SCHEDULER_ERROR_NOT_INITIALIZED;
    }

    uint32_t current_time = systick_get_ms();

    for (uint32_t i = 0; i < scheduled_count; i++) {
        scheduled_sensors[i].next_due_ms =
            current_time + scheduled_sensors[i].period_ms;
        scheduled_sensors[i].last_exec_ms = 0;
        scheduled_sensors[i].execution_count = 0;
        scheduled_sensors[i].miss_count = 0;
    }

    return SENSOR_SCHEDULER_OK;
}

uint32_t sensor_scheduler_get_current_time(void)
{
    return systick_get_ms();
}
