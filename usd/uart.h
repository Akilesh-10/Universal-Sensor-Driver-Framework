#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stdbool.h>

#include "stm32f407xx.h"
#include "ring_buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UART_1 = 0,
    UART_2,
    UART_3,
    UART_4,
    UART_5,
    UART_6
} uart_num_t;

typedef struct {
    uint32_t baudrate;
    uint32_t data_bits;
    uint32_t stop_bits;
    uint32_t parity;
    bool hw_flow_control;
    bool use_interrupt;
} uart_config_t;

typedef enum {
    UART_OK = 0,
    UART_ERROR_INVALID_PARAM,
    UART_ERROR_NOT_INITIALIZED,
    UART_ERROR_BUSY,
    UART_ERROR_TIMEOUT,
    UART_ERROR_BUFFER_FULL,
    UART_ERROR_BUFFER_EMPTY
} uart_result_t;

uart_result_t uart_init(uart_num_t uart, const uart_config_t *config, ring_buffer_t *rx_buffer, ring_buffer_t *tx_buffer);
uart_result_t uart_deinit(uart_num_t uart);
uart_result_t uart_putc(uart_num_t uart, uint8_t data);
uart_result_t uart_puts(uart_num_t uart, const char *str);
uart_result_t uart_write(uart_num_t uart, const uint8_t *data, uint32_t len);
bool uart_data_available(uart_num_t uart);
uart_result_t uart_getc(uart_num_t uart, uint8_t *data);
uart_result_t uart_read(uart_num_t uart, uint8_t *data, uint32_t max_len, uint32_t *bytes_read);
uart_result_t uart_flush(uart_num_t uart);
uint32_t uart_rx_count(uart_num_t uart);
uart_result_t uart_getc_blocking(uart_num_t uart, uint8_t *data, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif
