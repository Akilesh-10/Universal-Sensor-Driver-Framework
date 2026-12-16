#include "sensor_health.h"
#include "systick.h"
#include <string.h>

#define HEALTH_MAX_TRACKED_SENSORS 16
#define HEALTH_CONSECUTIVE_FAILURE_THRESHOLD 5
#define HEALTH_SUCCESS_RATE_THRESHOLD 0.9f
#define HEALTH_DEGRADED_THRESHOLD 0.5f

typedef struct {
    sensor_id_t id;
    sensor_health_stats_t stats;
} tracked_sensor_t;

static tracked_sensor_t tracked_sensors[HEALTH_MAX_TRACKED_SENSORS];
static uint32_t tracked_count = 0;
static bool health_initialized = false;

static tracked_sensor_t* find_or_create_sensor(sensor_id_t id)
{
    for (uint32_t i = 0; i < tracked_count; i++) {
        if (tracked_sensors[i].id == id) {
            return &tracked_sensors[i];
        }
    }

    if (tracked_count < HEALTH_MAX_TRACKED_SENSORS) {
        tracked_sensor_t *entry = &tracked_sensors[tracked_count];
        entry->id = id;
        memset(&entry->stats, 0, sizeof(sensor_health_stats_t));
        entry->stats.health_state = SENSOR_HEALTH_UNKNOWN;
        tracked_count++;
        return entry;
    }

    return NULL;
}

static void update_health_state(tracked_sensor_t *entry)
{
    if (entry == NULL) {
        return;
    }

    uint32_t total = entry->stats.total_reads;
    if (total == 0) {
        entry->stats.health_state = SENSOR_HEALTH_UNKNOWN;
        return;
    }

    float success_rate = (float)entry->stats.successful_reads / (float)total;

    if (entry->stats.consecutive_failures >= HEALTH_CONSECUTIVE_FAILURE_THRESHOLD) {
        entry->stats.health_state = SENSOR_HEALTH_FAILED;
    } else if (entry->stats.consecutive_failures > 0 &&
               success_rate < HEALTH_DEGRADED_THRESHOLD) {
        entry->stats.health_state = SENSOR_HEALTH_DEGRADED;
    } else if (success_rate >= HEALTH_SUCCESS_RATE_THRESHOLD &&
               entry->stats.consecutive_failures == 0) {
        entry->stats.health_state = SENSOR_HEALTH_OK;
    } else if (success_rate < HEALTH_DEGRADED_THRESHOLD) {
        entry->stats.health_state = SENSOR_HEALTH_DEGRADED;
    } else {
        entry->stats.health_state = SENSOR_HEALTH_OK;
    }
}

void sensor_health_init(void)
{
    memset(tracked_sensors, 0, sizeof(tracked_sensors));
    tracked_count = 0;
    health_initialized = true;
}

void sensor_health_record_success(sensor_id_t id)
{
    if (!health_initialized) {
        return;
    }

    tracked_sensor_t *entry = find_or_create_sensor(id);
    if (entry == NULL) {
        return;
    }

    entry->stats.total_reads++;
    entry->stats.successful_reads++;
    entry->stats.consecutive_failures = 0;
    entry->stats.last_success_time = systick_get_ms();

    update_health_state(entry);
}

void sensor_health_record_failure(sensor_id_t id, sensor_status_t error_type)
{
    if (!health_initialized) {
        return;
    }

    tracked_sensor_t *entry = find_or_create_sensor(id);
    if (entry == NULL) {
        return;
    }

    entry->stats.total_reads++;
    entry->stats.failed_reads++;
    entry->stats.consecutive_failures++;
    entry->stats.last_failure_time = systick_get_ms();

    if (error_type == SENSOR_STATUS_COMM_ERROR) {
        entry->stats.communication_errors++;
    } else if (error_type == SENSOR_STATUS_TIMEOUT) {
        entry->stats.timeout_errors++;
    }

    update_health_state(entry);
}

const sensor_health_stats_t* sensor_health_get_stats(sensor_id_t id)
{
    if (!health_initialized) {
        return NULL;
    }

    tracked_sensor_t *entry = find_or_create_sensor(id);
    if (entry == NULL) {
        return NULL;
    }

    return &entry->stats;
}

sensor_health_state_t sensor_health_get_state(sensor_id_t id)
{
    if (!health_initialized) {
        return SENSOR_HEALTH_UNKNOWN;
    }

    tracked_sensor_t *entry = find_or_create_sensor(id);
    if (entry == NULL) {
        return SENSOR_HEALTH_UNKNOWN;
    }

    return entry->stats.health_state;
}

bool sensor_health_needs_reset(sensor_id_t id)
{
    if (!health_initialized) {
        return false;
    }

    tracked_sensor_t *entry = find_or_create_sensor(id);
    if (entry == NULL) {
        return false;
    }

    return (entry->stats.health_state == SENSOR_HEALTH_FAILED);
}

void sensor_health_reset_stats(sensor_id_t id)
{
    if (!health_initialized) {
        return;
    }

    tracked_sensor_t *entry = find_or_create_sensor(id);
    if (entry == NULL) {
        return;
    }

    memset(&entry->stats, 0, sizeof(sensor_health_stats_t));
    entry->stats.health_state = SENSOR_HEALTH_UNKNOWN;
}

const char* sensor_health_state_string(sensor_health_state_t state)
{
    switch (state) {
        case SENSOR_HEALTH_OK:
            return "OK";
        case SENSOR_HEALTH_DEGRADED:
            return "DEGRADED";
        case SENSOR_HEALTH_FAILED:
            return "FAILED";
        case SENSOR_HEALTH_UNKNOWN:
        default:
            return "UNKNOWN";
    }
}
