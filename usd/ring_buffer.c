#include "ring_buffer.h"

#include <string.h>

ring_buffer_result_t ring_buffer_init(ring_buffer_t *rb, uint8_t *buffer,
                                      uint32_t capacity)
{
    if (rb == NULL || buffer == NULL || capacity == 0) {
        return RING_BUFFER_ERROR_INVALID;
    }

    rb->buffer = buffer;
    rb->capacity = capacity;
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    rb->overflow_count = 0;
    rb->state = RING_BUFFER_STATE_READY;

    memset(rb->buffer, 0, capacity);

    return RING_BUFFER_OK;
}

void ring_buffer_deinit(ring_buffer_t *rb)
{
    if (rb == NULL) {
        return;
    }

    rb->buffer = NULL;
    rb->capacity = 0;
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    rb->overflow_count = 0;
    rb->state = RING_BUFFER_STATE_UNINITIALIZED;
}

bool ring_buffer_is_full(const ring_buffer_t *rb)
{
    if (rb == NULL) {
        return false;
    }

    return (rb->count >= rb->capacity);
}

bool ring_buffer_is_empty(const ring_buffer_t *rb)
{
    if (rb == NULL) {
        return true;
    }

    return (rb->count == 0);
}

uint32_t ring_buffer_count(const ring_buffer_t *rb)
{
    if (rb == NULL) {
        return 0;
    }

    return rb->count;
}

uint32_t ring_buffer_available(const ring_buffer_t *rb)
{
    if (rb == NULL) {
        return 0;
    }

    return (rb->capacity - rb->count);
}

ring_buffer_result_t ring_buffer_push(ring_buffer_t *rb, uint8_t data)
{
    if (rb == NULL) {
        return RING_BUFFER_ERROR_NULL;
    }

    if (rb->state != RING_BUFFER_STATE_READY &&
        rb->state != RING_BUFFER_STATE_RUNNING) {
        return RING_BUFFER_ERROR_INVALID;
    }

    if (rb->count >= rb->capacity) {
        rb->overflow_count++;
        rb->state = RING_BUFFER_STATE_ERROR;
        return RING_BUFFER_FULL;
    }

    rb->buffer[rb->head] = data;
    rb->head = (rb->head + 1) % rb->capacity;
    rb->count++;
    rb->state = RING_BUFFER_STATE_RUNNING;

    return RING_BUFFER_OK;
}

ring_buffer_result_t ring_buffer_pop(ring_buffer_t *rb, uint8_t *data)
{
    if (rb == NULL || data == NULL) {
        return RING_BUFFER_ERROR_NULL;
    }

    if (rb->state == RING_BUFFER_STATE_UNINITIALIZED) {
        return RING_BUFFER_ERROR_INVALID;
    }

    if (rb->count == 0) {
        rb->state = RING_BUFFER_STATE_READY;
        return RING_BUFFER_EMPTY;
    }

    *data = rb->buffer[rb->tail];
    rb->tail = (rb->tail + 1) % rb->capacity;
    rb->count--;

    return RING_BUFFER_OK;
}

ring_buffer_result_t ring_buffer_peek(const ring_buffer_t *rb, uint8_t *data)
{
    if (rb == NULL || data == NULL) {
        return RING_BUFFER_ERROR_NULL;
    }

    if (rb->state == RING_BUFFER_STATE_UNINITIALIZED) {
        return RING_BUFFER_ERROR_INVALID;
    }

    if (rb->count == 0) {
        return RING_BUFFER_EMPTY;
    }

    *data = rb->buffer[rb->tail];

    return RING_BUFFER_OK;
}

void ring_buffer_clear(ring_buffer_t *rb)
{
    if (rb == NULL) {
        return;
    }

    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    rb->state = RING_BUFFER_STATE_READY;
}

uint32_t ring_buffer_get_overflow_count(const ring_buffer_t *rb)
{
    if (rb == NULL) {
        return 0;
    }

    return rb->overflow_count;
}

void ring_buffer_reset_overflow_count(ring_buffer_t *rb)
{
    if (rb == NULL) {
        return;
    }

    rb->overflow_count = 0;
}
