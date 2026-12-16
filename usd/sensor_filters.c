#include "sensor_filters.h"
#include <stdlib.h>
#include <string.h>

bool filter_init(sensor_filter_state_t *state, const sensor_filter_config_t *config)
{
    if (state == NULL || config == NULL) {
        return false;
    }

    if (config->type == FILTER_TYPE_NONE) {
        state->type = FILTER_TYPE_NONE;
        state->initialized = true;
        return true;
    }

    state->type = config->type;
    state->alpha = config->alpha;
    state->initialized = false;
    state->previous_output = 0.0f;

    switch (config->type) {
        case FILTER_TYPE_MOVING_AVERAGE:
            if (config->window_size == 0 || config->window_size > 100) {
                return false;
            }
            state->window_buffer = (float*)malloc(config->window_size * sizeof(float));
            if (state->window_buffer == NULL) {
                return false;
            }
            memset(state->window_buffer, 0, config->window_size * sizeof(float));
            state->window_size = config->window_size;
            state->window_index = 0;
            state->window_count = 0;
            state->window_sum = 0.0f;
            break;

        case FILTER_TYPE_EXPONENTIAL:
        case FILTER_TYPE_LOW_PASS:
        case FILTER_TYPE_HIGH_PASS:
            if (config->alpha < 0.0f || config->alpha > 1.0f) {
                return false;
            }
            break;

        default:
            break;
    }

    state->initialized = true;
    return true;
}

float filter_update(sensor_filter_state_t *state, float input)
{
    if (state == NULL) {
        return input;
    }

    switch (state->type) {
        case FILTER_TYPE_NONE:
            return input;

        case FILTER_TYPE_LOW_PASS:
            if (!state->initialized) {
                state->initialized = true;
                state->previous_output = input;
            }
            state->previous_output = (state->alpha * input) +
                                     ((1.0f - state->alpha) * state->previous_output);
            return state->previous_output;

        case FILTER_TYPE_HIGH_PASS:
            if (!state->initialized) {
                state->initialized = true;
                state->previous_output = 0.0f;
            }
            state->previous_output = (state->alpha * (input - state->previous_output)) +
                                     ((1.0f - state->alpha) * state->previous_output);
            return input - state->previous_output;

        case FILTER_TYPE_MOVING_AVERAGE:
            if (state->window_size == 0) {
                return input;
            }

            state->window_sum -= state->window_buffer[state->window_index];
            state->window_buffer[state->window_index] = input;
            state->window_sum += input;

            state->window_index++;
            if (state->window_index >= state->window_size) {
                state->window_index = 0;
            }

            if (state->window_count < state->window_size) {
                state->window_count++;
            }

            state->initialized = true;
            return state->window_sum / state->window_count;

        case FILTER_TYPE_EXPONENTIAL:
            if (!state->initialized) {
                state->initialized = true;
                state->previous_output = input;
                return input;
            }

            state->previous_output = (state->alpha * input) +
                                     ((1.0f - state->alpha) * state->previous_output);
            return state->previous_output;

        default:
            return input;
    }
}

void filter_reset(sensor_filter_state_t *state)
{
    if (state == NULL) {
        return;
    }

    state->initialized = false;
    state->previous_output = 0.0f;

    if (state->window_buffer != NULL) {
        memset(state->window_buffer, 0, state->window_size * sizeof(float));
    }

    state->window_index = 0;
    state->window_count = 0;
    state->window_sum = 0.0f;
}

filter_type_t filter_get_type(const sensor_filter_state_t *state)
{
    if (state == NULL) {
        return FILTER_TYPE_NONE;
    }

    return state->type;
}
