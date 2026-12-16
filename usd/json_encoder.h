#ifndef JSON_ENCODER_H
#define JSON_ENCODER_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    JSON_OK = 0,
    JSON_ERROR_NULL,
    JSON_ERROR_BUFFER_TOO_SMALL,
    JSON_ERROR_INVALID_PARAM,
    JSON_ERROR_FORMAT_FAIL
} json_result_t;

json_result_t json_encode_sensor_data(const sensor_data_t *data, char *buffer,
                                      uint32_t buffer_size);

json_result_t json_encode_sensor_array(const sensor_data_t *data, uint32_t count,
                                       char *buffer, uint32_t buffer_size);

json_result_t json_encode_system_status(char *buffer, uint32_t buffer_size);

json_result_t json_encode_sensor_health(sensor_id_t id, char *buffer,
                                        uint32_t buffer_size);

uint32_t json_get_required_size(uint32_t data_count);

json_result_t json_append_field(char *json, const char *field_name,
                               const char *field_value, uint32_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif
