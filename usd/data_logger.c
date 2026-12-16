#include "data_logger.h"
#include "systick.h"
#include <string.h>

static data_log_entry_t *log_buffer = NULL;
static uint32_t log_buffer_size = 0;
static uint32_t log_count = 0;
static uint32_t log_head = 0;
static uint32_t log_tail = 0;
static bool logger_initialized = false;
static bool logger_full = false;

data_logger_result_t data_logger_init(uint32_t buffer_size, uint8_t *buffer)
{
    if (buffer_size == 0 || buffer == NULL) {
        return DATA_LOGGER_ERROR_INVALID_PARAM;
    }

    uint32_t entry_count = buffer_size / sizeof(data_log_entry_t);
    if (entry_count == 0) {
        return DATA_LOGGER_ERROR_INVALID_PARAM;
    }

    log_buffer = (data_log_entry_t *)buffer;
    log_buffer_size = entry_count;
    log_count = 0;
    log_head = 0;
    log_tail = 0;
    logger_full = false;
    logger_initialized = true;

    memset(buffer, 0, entry_count * sizeof(data_log_entry_t));

    return DATA_LOGGER_OK;
}

data_logger_result_t data_logger_deinit(void)
{
    if (!logger_initialized) {
        return DATA_LOGGER_ERROR_NOT_INITIALIZED;
    }

    log_buffer = NULL;
    log_buffer_size = 0;
    log_count = 0;
    log_head = 0;
    log_tail = 0;
    logger_full = false;
    logger_initialized = false;

    return DATA_LOGGER_OK;
}

data_logger_result_t data_logger_log_measurement(const sensor_data_t *data)
{
    if (!logger_initialized || data == NULL) {
        return DATA_LOGGER_ERROR_INVALID_PARAM;
    }

    if (log_count >= log_buffer_size) {
        logger_full = true;
        return DATA_LOGGER_ERROR_FULL;
    }

    data_log_entry_t *entry = &log_buffer[log_head];
    entry->type = LOG_TYPE_MEASUREMENT;
    entry->sensor_id = data->sensor_id;
    entry->timestamp_ms = data->timestamp_ms;
    entry->data = *data;
    entry->health_state = sensor_health_get_state(data->sensor_id);
    memset(entry->message, 0, sizeof(entry->message));

    log_head = (log_head + 1) % log_buffer_size;
    if (logger_full) {
        log_tail = (log_tail + 1) % log_buffer_size;
    } else {
        log_count++;
    }

    return DATA_LOGGER_OK;
}

data_logger_result_t data_logger_log_event(data_log_type_t type, const char *message)
{
    if (!logger_initialized || message == NULL) {
        return DATA_LOGGER_ERROR_INVALID_PARAM;
    }

    if (log_count >= log_buffer_size) {
        logger_full = true;
        return DATA_LOGGER_ERROR_FULL;
    }

    data_log_entry_t *entry = &log_buffer[log_head];
    entry->type = type;
    entry->sensor_id = SENSOR_ID_INVALID;
    entry->timestamp_ms = systick_get_ms();
    memset(&entry->data, 0, sizeof(sensor_data_t));
    entry->health_state = SENSOR_HEALTH_UNKNOWN;

    strncpy(entry->message, message, sizeof(entry->message) - 1);
    entry->message[sizeof(entry->message) - 1] = '\0';

    log_head = (log_head + 1) % log_buffer_size;
    if (logger_full) {
        log_tail = (log_tail + 1) % log_buffer_size;
    } else {
        log_count++;
    }

    return DATA_LOGGER_OK;
}

data_logger_result_t data_logger_log_health(sensor_id_t id)
{
    if (!logger_initialized) {
        return DATA_LOGGER_ERROR_NOT_INITIALIZED;
    }

    data_log_entry_t *entry = &log_buffer[log_head];
    entry->type = LOG_TYPE_STATUS;
    entry->sensor_id = id;
    entry->timestamp_ms = systick_get_ms();
    memset(&entry->data, 0, sizeof(sensor_data_t));
    entry->health_state = sensor_health_get_state(id);
    memset(entry->message, 0, sizeof(entry->message));

    log_head = (log_head + 1) % log_buffer_size;
    if (logger_full) {
        log_tail = (log_tail + 1) % log_buffer_size;
    } else {
        log_count++;
    }

    return DATA_LOGGER_OK;
}

data_logger_result_t data_logger_get_entry(uint32_t index, data_log_entry_t *entry)
{
    if (!logger_initialized || entry == NULL) {
        return DATA_LOGGER_ERROR_INVALID_PARAM;
    }

    if (index >= log_count) {
        return DATA_LOGGER_ERROR_NOT_FOUND;
    }

    uint32_t actual_index = (log_tail + index) % log_buffer_size;
    *entry = log_buffer[actual_index];

    return DATA_LOGGER_OK;
}

uint32_t data_logger_get_count(void)
{
    return log_count;
}

data_logger_result_t data_logger_get_oldest(data_log_entry_t *entry)
{
    if (!logger_initialized || entry == NULL) {
        return DATA_LOGGER_ERROR_INVALID_PARAM;
    }

    if (log_count == 0) {
        return DATA_LOGGER_ERROR_NOT_FOUND;
    }

    *entry = log_buffer[log_tail];
    return DATA_LOGGER_OK;
}

bool data_logger_is_full(void)
{
    return logger_full;
}

data_logger_result_t data_logger_clear(void)
{
    if (!logger_initialized) {
        return DATA_LOGGER_ERROR_NOT_INITIALIZED;
    }

    for (uint32_t i = 0; i < log_buffer_size; i++) {
        memset(&log_buffer[i], 0, sizeof(data_log_entry_t));
    }

    log_count = 0;
    log_head = 0;
    log_tail = 0;
    logger_full = false;

    return DATA_LOGGER_OK;
}

void data_logger_get_status(uint32_t *count, uint32_t *buffer_size, uint32_t *buffer_used)
{
    if (count != NULL) {
        *count = log_count;
    }

    if (buffer_size != NULL) {
        *buffer_size = log_buffer_size;
    }

    if (buffer_used != NULL) {
        *buffer_used = log_count * sizeof(data_log_entry_t);
    }
}

data_logger_result_t data_logger_flush(void)
{
    return DATA_LOGGER_OK;
}
