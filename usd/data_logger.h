#ifndef DATA_LOGGER_H
#define DATA_LOGGER_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"
#include "sensor_health.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LOG_TYPE_MEASUREMENT = 0,
    LOG_TYPE_STATUS,
    LOG_TYPE_ERROR,
    LOG_TYPE_EVENT
} data_log_type_t;

typedef struct {
    data_log_type_t type;
    sensor_id_t sensor_id;
    uint32_t timestamp_ms;
    sensor_data_t data;
    sensor_health_state_t health_state;
    char message[64];
} data_log_entry_t;

typedef enum {
    DATA_LOGGER_OK = 0,
    DATA_LOGGER_ERROR_NULL,
    DATA_LOGGER_ERROR_NOT_INITIALIZED,
    DATA_LOGGER_ERROR_FULL,
    DATA_LOGGER_ERROR_INVALID_PARAM,
    DATA_LOGGER_ERROR_BUFFER_OVERFLOW,
    DATA_LOGGER_ERROR_NOT_FOUND
} data_logger_result_t;

data_logger_result_t data_logger_init(uint32_t buffer_size, uint8_t *buffer);
data_logger_result_t data_logger_deinit(void);
data_logger_result_t data_logger_log_measurement(const sensor_data_t *data);
data_logger_result_t data_logger_log_event(data_log_type_t type, const char *message);
data_logger_result_t data_logger_log_health(sensor_id_t id);
data_logger_result_t data_logger_get_entry(uint32_t index, data_log_entry_t *entry);
uint32_t data_logger_get_count(void);
data_logger_result_t data_logger_get_oldest(data_log_entry_t *entry);
bool data_logger_is_full(void);
data_logger_result_t data_logger_clear(void);
void data_logger_get_status(uint32_t *count, uint32_t *buffer_size, uint32_t *buffer_used);
data_logger_result_t data_logger_flush(void);

#ifdef __cplusplus
}
#endif

#endif
