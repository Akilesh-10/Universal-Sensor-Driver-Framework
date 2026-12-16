#ifndef SYSTEM_CLOCK_H
#define SYSTEM_CLOCK_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HSE_CLOCK_FREQ       8000000UL
#define SYSTEM_CLOCK_FREQ    168000000UL

#define AHB_CLOCK_FREQ       168000000UL
#define APB1_CLOCK_FREQ      42000000UL
#define APB2_CLOCK_FREQ      84000000UL

#define USART3_CLOCK_FREQ    APB1_CLOCK_FREQ

typedef enum {
    SYSTEM_CLOCK_OK = 0,
    SYSTEM_CLOCK_ERROR_HSE_FAILED,
    SYSTEM_CLOCK_ERROR_PLL_FAILED,
    SYSTEM_CLOCK_ERROR_TIMEOUT,
    SYSTEM_CLOCK_ERROR_INVALID_CONFIG
} system_clock_result_t;

system_clock_result_t system_clock_init(void);

uint32_t system_clock_get_frequency(void);

bool system_clock_is_ready(void);

system_clock_result_t system_clock_wait_ready(uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
