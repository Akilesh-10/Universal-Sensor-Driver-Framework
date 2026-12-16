#include "uart.h"
#include "systick.h"

#include <stddef.h>

static USART_TypeDef *const uart_bases[] = {
    USART1,
    USART2,
    USART3,
    UART4,
    UART5,
    USART6
};

static ring_buffer_t *uart_rx_buffers[6] = {
    NULL, NULL, NULL, NULL, NULL, NULL
};

static ring_buffer_t *uart_tx_buffers[6] = {
    NULL, NULL, NULL, NULL, NULL, NULL
};

static bool uart_initialized[6] = {
    false, false, false, false, false, false
};

static bool is_valid_uart(uart_num_t uart)
{
    return uart <= UART_6;
}

static USART_TypeDef *get_uart_reg(uart_num_t uart)
{
    if (!is_valid_uart(uart)) {
        return NULL;
    }

    return uart_bases[uart];
}

static void uart_enable_clock(uart_num_t uart)
{
    switch (uart) {

        case UART_1:
            RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
            break;

        case UART_2:
            RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
            break;

        case UART_3:
            RCC->APB1ENR |= RCC_APB1ENR_USART3EN;
            break;

        case UART_4:
            RCC->APB1ENR |= RCC_APB1ENR_UART4EN;
            break;

        case UART_5:
            RCC->APB1ENR |= RCC_APB1ENR_UART5EN;
            break;

        case UART_6:
            RCC->APB2ENR |= RCC_APB2ENR_USART6EN;
            break;

        default:
            break;
    }

    __NOP();
    __NOP();
}

static uint32_t uart_get_input_clock(uart_num_t uart)
{
    uint32_t hclk = SystemCoreClock;
    uint32_t ppre;

    if (uart == UART_1 || uart == UART_6) {

        ppre = (RCC->CFGR & RCC_CFGR_PPRE2) >>
               RCC_CFGR_PPRE2_Pos;

        switch (ppre) {
            case 0:
            case 1:
            case 2:
            case 3:
                return hclk;

            case 4:
                return hclk / 2U;

            case 5:
                return hclk / 4U;

            case 6:
                return hclk / 8U;

            default:
                return hclk / 16U;
        }

    } else {

        ppre = (RCC->CFGR & RCC_CFGR_PPRE1) >>
               RCC_CFGR_PPRE1_Pos;

        switch (ppre) {
            case 0:
            case 1:
            case 2:
            case 3:
                return hclk;

            case 4:
                return hclk / 2U;

            case 5:
                return hclk / 4U;

            case 6:
                return hclk / 8U;

            default:
                return hclk / 16U;
        }
    }
}

static void uart_configure_pins(uart_num_t uart)
{

    if (uart != UART_3) {
        return;
    }

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    (void)RCC->AHB1ENR;

    GPIOB->MODER &= ~(3U << (10U * 2U));
    GPIOB->MODER |=  (2U << (10U * 2U));

    GPIOB->OTYPER &= ~(1U << 10U);

    GPIOB->OSPEEDR &= ~(3U << (10U * 2U));
    GPIOB->OSPEEDR |=  (3U << (10U * 2U));

    GPIOB->PUPDR &= ~(3U << (10U * 2U));

    GPIOB->AFR[1] &= ~(0xFU << 8U);
    GPIOB->AFR[1] |=  (7U << 8U);

    GPIOB->MODER &= ~(3U << (11U * 2U));
    GPIOB->MODER |=  (2U << (11U * 2U));

    GPIOB->OTYPER &= ~(1U << 11U);

    GPIOB->OSPEEDR &= ~(3U << (11U * 2U));
    GPIOB->OSPEEDR |=  (3U << (11U * 2U));

    GPIOB->PUPDR &= ~(3U << (11U * 2U));

    GPIOB->AFR[1] &= ~(0xFU << 12U);
    GPIOB->AFR[1] |=  (7U << 12U);
}

static IRQn_Type get_uart_irqn(uart_num_t uart)
{
    switch (uart) {

        case UART_1:
            return USART1_IRQn;

        case UART_2:
            return USART2_IRQn;

        case UART_3:
            return USART3_IRQn;

        case UART_4:
            return UART4_IRQn;

        case UART_5:
            return UART5_IRQn;

        case UART_6:
            return USART6_IRQn;

        default:
            return USART3_IRQn;
    }
}

uart_result_t uart_init(
    uart_num_t uart,
    const uart_config_t *config,
    ring_buffer_t *rx_buffer,
    ring_buffer_t *tx_buffer)
{
    if (!is_valid_uart(uart) ||
        config == NULL ||
        rx_buffer == NULL) {

        return UART_ERROR_INVALID_PARAM;
    }

    if (config->baudrate == 0U) {
        return UART_ERROR_INVALID_PARAM;
    }

    uart_enable_clock(uart);

    uart_configure_pins(uart);

    USART_TypeDef *usart = get_uart_reg(uart);

    if (usart == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    usart->CR1 = 0U;
    usart->CR2 = 0U;
    usart->CR3 = 0U;

    uint32_t fck = uart_get_input_clock(uart);

    uint32_t usartdiv =
        (fck + (config->baudrate / 2U)) /
        config->baudrate;

    usart->BRR = usartdiv;

    if (config->data_bits == 9U) {
        usart->CR1 |= USART_CR1_M;
    }

    usart->CR2 &= ~USART_CR2_STOP;

    if (config->stop_bits == 2U) {
        usart->CR2 |= (2U << USART_CR2_STOP_Pos);
    }

    usart->CR1 &= ~(USART_CR1_PCE | USART_CR1_PS);

    if (config->parity == 1U) {

        usart->CR1 |= USART_CR1_PCE |
                      USART_CR1_PS;
    }
    else if (config->parity == 2U) {

        usart->CR1 |= USART_CR1_PCE;
    }

    if (config->hw_flow_control) {
        usart->CR3 |= USART_CR3_RTSE |
                      USART_CR3_CTSE;
    }

    uart_rx_buffers[uart] = rx_buffer;
    uart_tx_buffers[uart] = tx_buffer;

    if (config->use_interrupt) {

        usart->CR1 |= USART_CR1_RXNEIE;
        usart->CR3 |= USART_CR3_EIE;

        NVIC_SetPriority(get_uart_irqn(uart), 5U);
        NVIC_EnableIRQ(get_uart_irqn(uart));
    }

    usart->CR1 |= USART_CR1_TE |
                  USART_CR1_RE;

    usart->CR1 |= USART_CR1_UE;

    uart_initialized[uart] = true;

    return UART_OK;
}

uart_result_t uart_deinit(uart_num_t uart)
{
    if (!is_valid_uart(uart)) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!uart_initialized[uart]) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    USART_TypeDef *usart = get_uart_reg(uart);

    if (usart == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    usart->CR1 = 0U;
    usart->CR2 = 0U;
    usart->CR3 = 0U;

    NVIC_DisableIRQ(get_uart_irqn(uart));

    uart_rx_buffers[uart] = NULL;
    uart_tx_buffers[uart] = NULL;

    uart_initialized[uart] = false;

    return UART_OK;
}

uart_result_t uart_putc(uart_num_t uart, uint8_t data)
{
    if (!is_valid_uart(uart)) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!uart_initialized[uart]) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    USART_TypeDef *usart = get_uart_reg(uart);

    uint32_t timeout = 1000000U;

    while ((usart->SR & USART_SR_TXE) == 0U) {
        if (--timeout == 0U) {
            return UART_ERROR_TIMEOUT;
        }
    }

    usart->DR = data;

    return UART_OK;
}

uart_result_t uart_puts(uart_num_t uart, const char *str)
{
    if (!is_valid_uart(uart)) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!uart_initialized[uart]) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    if (str == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    while (*str != '\0') {

        if (uart_putc(uart, (uint8_t)*str) != UART_OK) {
            return UART_ERROR_TIMEOUT;
        }

        str++;
    }

    return UART_OK;
}

uart_result_t uart_write(
    uart_num_t uart,
    const uint8_t *data,
    uint32_t len)
{
    if (!is_valid_uart(uart)) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!uart_initialized[uart]) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    if (data == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    for (uint32_t i = 0U; i < len; i++) {

        if (uart_putc(uart, data[i]) != UART_OK) {
            return UART_ERROR_TIMEOUT;
        }
    }

    return UART_OK;
}

bool uart_data_available(uart_num_t uart)
{
    if (!is_valid_uart(uart) ||
        !uart_initialized[uart]) {

        return false;
    }

    if (uart_rx_buffers[uart] == NULL) {
        return false;
    }

    return !ring_buffer_is_empty(
        uart_rx_buffers[uart]);
}

uart_result_t uart_getc(
    uart_num_t uart,
    uint8_t *data)
{
    if (!is_valid_uart(uart)) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!uart_initialized[uart]) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    if (data == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (uart_rx_buffers[uart] == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (ring_buffer_pop(
            uart_rx_buffers[uart],
            data) != RING_BUFFER_OK) {

        return UART_ERROR_BUFFER_EMPTY;
    }

    return UART_OK;
}

uart_result_t uart_read(
    uart_num_t uart,
    uint8_t *data,
    uint32_t max_len,
    uint32_t *bytes_read)
{
    if (!is_valid_uart(uart)) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!uart_initialized[uart]) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    if (data == NULL || bytes_read == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    uint32_t count = 0U;

    while (count < max_len) {

        if (ring_buffer_pop(
                uart_rx_buffers[uart],
                &data[count]) == RING_BUFFER_OK) {

            count++;
        }
        else {
            break;
        }
    }

    *bytes_read = count;

    return UART_OK;
}

uart_result_t uart_flush(uart_num_t uart)
{
    if (!is_valid_uart(uart)) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!uart_initialized[uart]) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    if (uart_rx_buffers[uart] == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    ring_buffer_clear(uart_rx_buffers[uart]);

    return UART_OK;
}

uint32_t uart_rx_count(uart_num_t uart)
{
    if (!is_valid_uart(uart) ||
        !uart_initialized[uart]) {

        return 0U;
    }

    if (uart_rx_buffers[uart] == NULL) {
        return 0U;
    }

    return ring_buffer_count(
        uart_rx_buffers[uart]);
}

uart_result_t uart_getc_blocking(
    uart_num_t uart,
    uint8_t *data,
    uint32_t timeout_ms)
{
    if (!is_valid_uart(uart)) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!uart_initialized[uart]) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    if (data == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    uint32_t start = systick_get_ms();

    while (!uart_data_available(uart)) {

        if (systick_is_timeout(start, timeout_ms)) {
            return UART_ERROR_TIMEOUT;
        }
    }

    return uart_getc(uart, data);
}

void USART3_IRQHandler(void)
{
    USART_TypeDef *usart = USART3;

    uint32_t sr = usart->SR;

    if ((sr & USART_SR_RXNE) != 0U) {

        uint8_t data =
            (uint8_t)(usart->DR & 0xFFU);

        if (uart_rx_buffers[UART_3] != NULL) {

            ring_buffer_push(
                uart_rx_buffers[UART_3],
                data
            );
        }
    }

    if ((sr & (USART_SR_ORE |
               USART_SR_NE |
               USART_SR_FE |
               USART_SR_PE)) != 0U) {

        (void)usart->DR;
    }
}
