#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RING_BUFFER_OK = 0,
    RING_BUFFER_ERROR_NULL,
    RING_BUFFER_ERROR_INVALID,
    RING_BUFFER_FULL,
    RING_BUFFER_EMPTY,
    RING_BUFFER_OVERFLOW
} ring_buffer_result_t;

typedef enum {
    RING_BUFFER_STATE_UNINITIALIZED = 0,
    RING_BUFFER_STATE_READY,
    RING_BUFFER_STATE_RUNNING,
    RING_BUFFER_STATE_ERROR
} ring_buffer_state_t;

typedef struct {
    uint8_t *buffer;
    uint32_t capacity;
    volatile uint32_t head;
    volatile uint32_t tail;
    volatile uint32_t count;
    uint32_t overflow_count;
    ring_buffer_state_t state;
} ring_buffer_t;

ring_buffer_result_t ring_buffer_init(ring_buffer_t *rb, uint8_t *buffer,
                                      uint32_t capacity);

void ring_buffer_deinit(ring_buffer_t *rb);

bool ring_buffer_is_full(const ring_buffer_t *rb);

bool ring_buffer_is_empty(const ring_buffer_t *rb);

uint32_t ring_buffer_count(const ring_buffer_t *rb);

uint32_t ring_buffer_available(const ring_buffer_t *rb);

ring_buffer_result_t ring_buffer_push(ring_buffer_t *rb, uint8_t data);

ring_buffer_result_t ring_buffer_pop(ring_buffer_t *rb, uint8_t *data);

ring_buffer_result_t ring_buffer_peek(const ring_buffer_t *rb, uint8_t *data);

void ring_buffer_clear(ring_buffer_t *rb);

uint32_t ring_buffer_get_overflow_count(const ring_buffer_t *rb);

void ring_buffer_reset_overflow_count(ring_buffer_t *rb);

#ifdef __cplusplus
}
#endif

#endif
