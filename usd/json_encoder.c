#include "json_encoder.h"

#include <stdio.h>
#include <string.h>

json_result_t json_encode_sensor_data(const sensor_data_t *data, char *buffer,
                                      uint32_t buffer_size)
{
    if (data == NULL || buffer == NULL || buffer_size == 0) {
        return JSON_ERROR_NULL;
    }

    int written = snprintf(
        buffer, buffer_size,
        "{\"sensor_id\":%d,\"type\":%d,\"timestamp_ms\":%lu,\"value\":%.4f}",
        (int)data->sensor_id,
        (int)data->type,
        (unsigned long)data->timestamp_ms,
        (double)data->data.raw_value
    );

    if (written < 0 || (uint32_t)written >= buffer_size) {
        return JSON_ERROR_BUFFER_TOO_SMALL;
    }

    return JSON_OK;
}

json_result_t json_encode_sensor_array(const sensor_data_t *data, uint32_t count,
                                       char *buffer, uint32_t buffer_size)
{
    if (data == NULL || buffer == NULL || buffer_size == 0) {
        return JSON_ERROR_NULL;
    }

    uint32_t offset = 0;
    int written = snprintf(buffer + offset, buffer_size - offset, "[");
    if (written < 0 || (uint32_t)written >= buffer_size - offset) {
        return JSON_ERROR_BUFFER_TOO_SMALL;
    }
    offset += (uint32_t)written;

    for (uint32_t i = 0; i < count; i++) {
        char item[96];

        if (json_encode_sensor_data(&data[i], item, sizeof(item)) != JSON_OK) {
            return JSON_ERROR_FORMAT_FAIL;
        }

        written = snprintf(
            buffer + offset, buffer_size - offset, "%s%s",
            item, (i + 1 < count) ? "," : ""
        );

        if (written < 0 || (uint32_t)written >= buffer_size - offset) {
            return JSON_ERROR_BUFFER_TOO_SMALL;
        }

        offset += (uint32_t)written;
    }

    written = snprintf(buffer + offset, buffer_size - offset, "]");
    if (written < 0 || (uint32_t)written >= buffer_size - offset) {
        return JSON_ERROR_BUFFER_TOO_SMALL;
    }

    return JSON_OK;
}

json_result_t json_encode_system_status(char *buffer, uint32_t buffer_size)
{
    if (buffer == NULL || buffer_size == 0) {
        return JSON_ERROR_NULL;
    }

    int written = snprintf(buffer, buffer_size, "{\"status\":\"ok\"}");
    if (written < 0 || (uint32_t)written >= buffer_size) {
        return JSON_ERROR_BUFFER_TOO_SMALL;
    }

    return JSON_OK;
}

json_result_t json_encode_sensor_health(sensor_id_t id, char *buffer,
                                        uint32_t buffer_size)
{
    if (buffer == NULL || buffer_size == 0) {
        return JSON_ERROR_NULL;
    }

    int written = snprintf(buffer, buffer_size, "{\"sensor_id\":%d}", (int)id);
    if (written < 0 || (uint32_t)written >= buffer_size) {
        return JSON_ERROR_BUFFER_TOO_SMALL;
    }

    return JSON_OK;
}

uint32_t json_get_required_size(uint32_t data_count)
{
    return (data_count * 80) + 8;
}

json_result_t json_append_field(char *json, const char *field_name,
                                const char *field_value, uint32_t buffer_size)
{
    if (json == NULL || field_name == NULL || field_value == NULL || buffer_size == 0) {
        return JSON_ERROR_NULL;
    }

    uint32_t current_len = (uint32_t)strlen(json);
    int written = snprintf(
        json + current_len, buffer_size - current_len,
        "\"%s\":\"%s\",", field_name, field_value
    );

    if (written < 0 || (uint32_t)written >= buffer_size - current_len) {
        return JSON_ERROR_BUFFER_TOO_SMALL;
    }

    return JSON_OK;
}
