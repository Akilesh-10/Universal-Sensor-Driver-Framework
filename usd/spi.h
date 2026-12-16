#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f407xx.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
SPI_1 = 0,
SPI_2,
SPI_3
} spi_num_t;

typedef enum {
SPI_MODE_0 = 0,
SPI_MODE_1,
SPI_MODE_2,
SPI_MODE_3
} spi_mode_t;

typedef enum {
SPI_DATA_SIZE_8BIT = 0,
SPI_DATA_SIZE_16BIT
} spi_data_size_t;

typedef enum {
SPI_BIT_ORDER_MSB_FIRST = 0,
SPI_BIT_ORDER_LSB_FIRST
} spi_bit_order_t;

typedef enum {
SPI_CLOCK_DIV_2 = 0,
SPI_CLOCK_DIV_4,
SPI_CLOCK_DIV_8,
SPI_CLOCK_DIV_16,
SPI_CLOCK_DIV_32,
SPI_CLOCK_DIV_64,
SPI_CLOCK_DIV_128,
SPI_CLOCK_DIV_256
} spi_clock_div_t;

typedef struct {
spi_mode_t mode;
spi_data_size_t data_size;
spi_bit_order_t bit_order;
spi_clock_div_t clock_div;
bool master_mode;
bool enable_irq;
bool enable_nss;
} spi_config_t;

typedef enum {
SPI_OK = 0,
SPI_ERROR_INVALID_PARAM,
SPI_ERROR_NOT_INITIALIZED,
SPI_ERROR_BUSY,
SPI_ERROR_TIMEOUT,
SPI_ERROR_MODE_FAIL,
SPI_ERROR_CRC_FAIL,
SPI_ERROR_UNDERFLOW,
SPI_ERROR_OVERFLOW
} spi_result_t;

spi_result_t spi_init(spi_num_t spi, const spi_config_t *config);

spi_result_t spi_deinit(spi_num_t spi);

spi_result_t spi_transmit_byte(spi_num_t spi, uint8_t data, uint32_t timeout_ms);

spi_result_t spi_receive_byte(spi_num_t spi, uint8_t *data, uint32_t timeout_ms);

spi_result_t spi_transfer(spi_num_t spi, const uint8_t *tx_data, uint8_t *rx_data, uint16_t len, uint32_t timeout_ms);

spi_result_t spi_transmit_buffer(spi_num_t spi, const uint8_t *data, uint16_t len, uint32_t
timeout_ms);

spi_result_t spi_receive_buffer(spi_num_t spi, uint8_t *data, uint16_t len, uint32_t
timeout_ms);

void spi_cs_control(spi_num_t spi, bool assert);

bool spi_is_busy(spi_num_t spi);

#ifdef __cplusplus
}
#endif

#endif
