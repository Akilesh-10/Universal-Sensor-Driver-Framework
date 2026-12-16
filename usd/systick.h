#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SYSTICK_OK = 0,
    SYSTICK_ERROR_BUSY,
    SYSTICK_ERROR_TIMEOUT,
    SYSTICK_ERROR_INVALID_PARAM
} systick_result_t;

systick_result_t systick_init(bool enable_interrupt);

uint32_t systick_get_ms(void);

uint32_t systick_get_us(void);

void systick_delay_ms(uint32_t ms);

void systick_delay_us(uint32_t us);

bool systick_is_timeout(uint32_t start_time, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
