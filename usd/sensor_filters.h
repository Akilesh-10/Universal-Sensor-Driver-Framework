#ifndef SENSOR_FILTERS_H
#define SENSOR_FILTERS_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    FILTER_TYPE_NONE = 0,
    FILTER_TYPE_LOW_PASS,
    FILTER_TYPE_HIGH_PASS,
    FILTER_TYPE_MOVING_AVERAGE,
    FILTER_TYPE_MEDIAN,
    FILTER_TYPE_EXPONENTIAL
} filter_type_t;

typedef struct {
    filter_type_t type;
    float alpha;
    uint16_t window_size;
    uint16_t sample_count;
} sensor_filter_config_t;

typedef struct {
    filter_type_t type;
    float alpha;
    float previous_output;
    bool initialized;
    float *window_buffer;
    uint16_t window_size;
    uint16_t window_index;
    uint16_t window_count;
    float window_sum;
} sensor_filter_state_t;

bool filter_init(sensor_filter_state_t *state, const sensor_filter_config_t *config);
float filter_update(sensor_filter_state_t *state, float input);
void filter_reset(sensor_filter_state_t *state);
filter_type_t filter_get_type(const sensor_filter_state_t *state);

#ifdef __cplusplus
}
#endif

#endif
