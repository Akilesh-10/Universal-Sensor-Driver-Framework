#include "i2c.h"
#include "systick.h"
#include <stddef.h>
#define I2C_PCLK1_FREQ       42000000UL
#define I2C_TIMEOUT_DEFAULT  100U
#define I2C_AF4              4U
static I2C_TypeDef *const i2c_bases[] =
{
    I2C1,
    I2C2,
    I2C3
};
static bool i2c_initialized[3] =
{
    false,
    false,
    false
};
static bool i2c_irq_enabled[3] =
{
    false,
    false,
    false
};
static uint32_t i2c_timeouts[3] =
{
    I2C_TIMEOUT_DEFAULT,
    I2C_TIMEOUT_DEFAULT,
    I2C_TIMEOUT_DEFAULT
};
static bool is_valid_i2c(i2c_num_t i2c)
{
    return (i2c >= I2C_1) && (i2c <= I2C_3);
}
static I2C_TypeDef *get_i2c_reg(i2c_num_t i2c)
{
    if (!is_valid_i2c(i2c))
    {
        return NULL;
    }
    return i2c_bases[(uint32_t)i2c];
}
static void i2c_enable_clock(i2c_num_t i2c)
{
    switch (i2c)
    {
        case I2C_1:
            RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
            break;
        case I2C_2:
            RCC->APB1ENR |= RCC_APB1ENR_I2C2EN;
            break;
        case I2C_3:
            RCC->APB1ENR |= RCC_APB1ENR_I2C3EN;
            break;
        default:
            break;
    }
    __asm volatile ("dsb");
}
static void i2c_disable_clock(i2c_num_t i2c)
{
    switch (i2c)
    {
        case I2C_1:
            RCC->APB1ENR &= ~RCC_APB1ENR_I2C1EN;
            break;
        case I2C_2:
            RCC->APB1ENR &= ~RCC_APB1ENR_I2C2EN;
            break;
        case I2C_3:
            RCC->APB1ENR &= ~RCC_APB1ENR_I2C3EN;
            break;
        default:
            break;
    }
}
static void i2c_configure_pins(i2c_num_t i2c)
{
    switch (i2c)
    {
        case I2C_1:
        {
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
            GPIOB->MODER &= ~(
                (3UL << (6U * 2U)) |
                (3UL << (7U * 2U))
            );
            GPIOB->MODER |= (
                (2UL << (6U * 2U)) |
                (2UL << (7U * 2U))
            );
            GPIOB->OTYPER |= (
                (1UL << 6U) |
                (1UL << 7U)
            );
            GPIOB->OSPEEDR &= ~(
                (3UL << (6U * 2U)) |
                (3UL << (7U * 2U))
            );
            GPIOB->OSPEEDR |= (
                (2UL << (6U * 2U)) |
                (2UL << (7U * 2U))
            );
            GPIOB->PUPDR &= ~(
                (3UL << (6U * 2U)) |
                (3UL << (7U * 2U))
            );
            GPIOB->PUPDR |= (
                (1UL << (6U * 2U)) |
                (1UL << (7U * 2U))
            );
            GPIOB->AFR[0] &= ~(
                (0xFUL << (6U * 4U)) |
                (0xFUL << (7U * 4U))
            );
            GPIOB->AFR[0] |= (
                (I2C_AF4 << (6U * 4U)) |
                (I2C_AF4 << (7U * 4U))
            );
            break;
        }
        case I2C_2:
        {
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
            GPIOB->MODER &= ~(
                (3UL << (10U * 2U)) |
                (3UL << (11U * 2U))
            );
            GPIOB->MODER |= (
                (2UL << (10U * 2U)) |
                (2UL << (11U * 2U))
            );
            GPIOB->OTYPER |= (
                (1UL << 10U) |
                (1UL << 11U)
            );
            GPIOB->OSPEEDR &= ~(
                (3UL << (10U * 2U)) |
                (3UL << (11U * 2U))
            );
            GPIOB->OSPEEDR |= (
                (2UL << (10U * 2U)) |
                (2UL << (11U * 2U))
            );
            GPIOB->PUPDR &= ~(
                (3UL << (10U * 2U)) |
                (3UL << (11U * 2U))
            );
            GPIOB->PUPDR |= (
                (1UL << (10U * 2U)) |
                (1UL << (11U * 2U))
            );
            GPIOB->AFR[1] &= ~(
                (0xFUL << ((10U - 8U) * 4U)) |
                (0xFUL << ((11U - 8U) * 4U))
            );
            GPIOB->AFR[1] |= (
                (I2C_AF4 << ((10U - 8U) * 4U)) |
                (I2C_AF4 << ((11U - 8U) * 4U))
            );
            break;
        }
        case I2C_3:
        {
            RCC->AHB1ENR |= (
                RCC_AHB1ENR_GPIOAEN |
                RCC_AHB1ENR_GPIOCEN
            );
            GPIOA->MODER &= ~(3UL << (8U * 2U));
            GPIOA->MODER |=  (2UL << (8U * 2U));
            GPIOA->OTYPER |= (1UL << 8U);
            GPIOA->OSPEEDR &= ~(3UL << (8U * 2U));
            GPIOA->OSPEEDR |=  (2UL << (8U * 2U));
            GPIOA->PUPDR &= ~(3UL << (8U * 2U));
            GPIOA->PUPDR |=  (1UL << (8U * 2U));
            GPIOA->AFR[1] &= ~(0xFUL << 0U);
            GPIOA->AFR[1] |=  (I2C_AF4 << 0U);
            GPIOC->MODER &= ~(3UL << (9U * 2U));
            GPIOC->MODER |=  (2UL << (9U * 2U));
            GPIOC->OTYPER |= (1UL << 9U);
            GPIOC->OSPEEDR &= ~(3UL << (9U * 2U));
            GPIOC->OSPEEDR |=  (2UL << (9U * 2U));
            GPIOC->PUPDR &= ~(3UL << (9U * 2U));
            GPIOC->PUPDR |=  (1UL << (9U * 2U));
            GPIOC->AFR[1] &= ~(0xFUL << ((9U - 8U) * 4U));
            GPIOC->AFR[1] |=  (
                I2C_AF4 << ((9U - 8U) * 4U)
            );
            break;
        }
        default:
            break;
    }
}
static uint32_t get_i2c_speed_frequency(i2c_speed_t speed)
{
    switch (speed)
    {
        case I2C_SPEED_STANDARD:
            return 100000UL;
        case I2C_SPEED_FAST:
            return 400000UL;
        default:
            return 100000UL;
    }
}
static i2c_result_t i2c_check_errors(I2C_TypeDef *i2c)
{
    uint32_t sr1 = i2c->SR1;
    if ((sr1 & I2C_SR1_BERR) != 0U)
    {
        i2c->SR1 &= ~I2C_SR1_BERR;
        return I2C_ERROR_BUS_ERROR;
    }
    if ((sr1 & I2C_SR1_ARLO) != 0U)
    {
        i2c->SR1 &= ~I2C_SR1_ARLO;
        return I2C_ERROR_ARBITRATION_LOST;
    }
    if ((sr1 & I2C_SR1_AF) != 0U)
    {
        i2c->SR1 &= ~I2C_SR1_AF;
        return I2C_ERROR_NACK_RECEIVED;
    }
    if ((sr1 & I2C_SR1_OVR) != 0U)
    {
        i2c->SR1 &= ~I2C_SR1_OVR;
        return I2C_ERROR_BUS_ERROR;
    }
    if ((sr1 & I2C_SR1_TIMEOUT) != 0U)
    {
        i2c->SR1 &= ~I2C_SR1_TIMEOUT;
        return I2C_ERROR_TIMEOUT;
    }
    return I2C_OK;
}
static i2c_result_t i2c_wait_for_flag(
    I2C_TypeDef *i2c,
    uint32_t flag,
    uint32_t timeout_ms)
{
    uint32_t start_time = systick_get_ms();
    while ((i2c->SR1 & flag) == 0U)
    {
        i2c_result_t error = i2c_check_errors(i2c);
        if (error != I2C_OK)
        {
            return error;
        }
        if (systick_is_timeout(start_time, timeout_ms))
        {
            return I2C_ERROR_TIMEOUT;
        }
    }
    return I2C_OK;
}
static i2c_result_t i2c_wait_bus_free(
    I2C_TypeDef *i2c,
    uint32_t timeout_ms)
{
    uint32_t start_time = systick_get_ms();
    while ((i2c->SR2 & I2C_SR2_BUSY) != 0U)
    {
        if (systick_is_timeout(start_time, timeout_ms))
        {
            return I2C_ERROR_BUSY;
        }
    }
    return I2C_OK;
}
static i2c_result_t i2c_send_start(
    I2C_TypeDef *i2c,
    uint32_t timeout_ms)
{
    i2c->CR1 |= I2C_CR1_START;
    return i2c_wait_for_flag(i2c, I2C_SR1_SB, timeout_ms);
}
static void i2c_send_stop(I2C_TypeDef *i2c)
{
    i2c->CR1 |= I2C_CR1_STOP;
}
static i2c_result_t i2c_send_address(
    I2C_TypeDef *i2c,
    uint16_t device_addr,
    bool read,
    uint32_t timeout_ms)
{
    i2c->DR = (uint8_t)((device_addr << 1U) |
                        (read ? 1U : 0U));
    i2c_result_t result = i2c_wait_for_flag(
        i2c,
        I2C_SR1_ADDR,
        timeout_ms
    );
    if (result != I2C_OK)
    {
        return result;
    }
    return I2C_OK;
}
static void i2c_clear_addr_flag(I2C_TypeDef *i2c)
{
    (void)i2c->SR1;
    (void)i2c->SR2;
}
i2c_result_t i2c_init(
    i2c_num_t i2c,
    const i2c_config_t *config)
{
    if (!is_valid_i2c(i2c) || config == NULL)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    I2C_TypeDef *i2c_reg = get_i2c_reg(i2c);
    if (i2c_reg == NULL)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    i2c_enable_clock(i2c);
    i2c_configure_pins(i2c);
    i2c_reg->CR1 |= I2C_CR1_SWRST;
    i2c_reg->CR1 &= ~I2C_CR1_SWRST;
    i2c_reg->CR1 &= ~I2C_CR1_PE;
    i2c_reg->CR2 &= ~I2C_CR2_FREQ;
    i2c_reg->CR2 |= 42U;
    i2c_reg->OAR1 = (1UL << 14U);
    i2c_reg->CR1 |= I2C_CR1_ACK;
    uint32_t speed =
        get_i2c_speed_frequency(config->speed);
    if (speed == 100000UL)
    {
        i2c_reg->CCR = 210U;
        i2c_reg->TRISE = 43U;
    }
    else
    {
        i2c_reg->CCR =
            I2C_CCR_FS | 35U;
        i2c_reg->TRISE = 13U;
    }
    i2c_timeouts[i2c] =
        (config->timeout_ms != 0U)
        ? config->timeout_ms
        : I2C_TIMEOUT_DEFAULT;
    i2c_irq_enabled[i2c] = false;
    if (config->enable_irq)
    {
        IRQn_Type ev_irq;
        IRQn_Type er_irq;
        switch (i2c)
        {
            case I2C_1:
                ev_irq = I2C1_EV_IRQn;
                er_irq = I2C1_ER_IRQn;
                break;
            case I2C_2:
                ev_irq = I2C2_EV_IRQn;
                er_irq = I2C2_ER_IRQn;
                break;
            case I2C_3:
                ev_irq = I2C3_EV_IRQn;
                er_irq = I2C3_ER_IRQn;
                break;
            default:
                return I2C_ERROR_INVALID_PARAM;
        }
        NVIC_SetPriority(ev_irq, 10U);
        NVIC_SetPriority(er_irq, 10U);
        NVIC_EnableIRQ(ev_irq);
        NVIC_EnableIRQ(er_irq);
        i2c_reg->CR2 |= (
            I2C_CR2_ITEVTEN |
            I2C_CR2_ITBUFEN |
            I2C_CR2_ITERREN
        );
        i2c_irq_enabled[i2c] = true;
    }
    else
    {
        i2c_reg->CR2 &= ~(
            I2C_CR2_ITEVTEN |
            I2C_CR2_ITBUFEN |
            I2C_CR2_ITERREN
        );
    }
    i2c_reg->CR1 |= I2C_CR1_PE;
    i2c_initialized[i2c] = true;
    return I2C_OK;
}
i2c_result_t i2c_deinit(i2c_num_t i2c)
{
    if (!is_valid_i2c(i2c))
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    if (!i2c_initialized[i2c])
    {
        return I2C_ERROR_NOT_INITIALIZED;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    if (i2c_reg == NULL)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    i2c_reg->CR1 &= ~I2C_CR1_PE;
    if (i2c_irq_enabled[i2c])
    {
        switch (i2c)
        {
            case I2C_1:
                NVIC_DisableIRQ(I2C1_EV_IRQn);
                NVIC_DisableIRQ(I2C1_ER_IRQn);
                break;
            case I2C_2:
                NVIC_DisableIRQ(I2C2_EV_IRQn);
                NVIC_DisableIRQ(I2C2_ER_IRQn);
                break;
            case I2C_3:
                NVIC_DisableIRQ(I2C3_EV_IRQn);
                NVIC_DisableIRQ(I2C3_ER_IRQn);
                break;
            default:
                break;
        }
        i2c_irq_enabled[i2c] = false;
    }
    i2c_disable_clock(i2c);
    i2c_initialized[i2c] = false;
    return I2C_OK;
}
i2c_result_t i2c_read_byte(
    i2c_num_t i2c,
    uint16_t device_addr,
    uint8_t *data)
{
    if (!is_valid_i2c(i2c) ||
        data == NULL ||
        device_addr > 0x7FU)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    if (!i2c_initialized[i2c])
    {
        return I2C_ERROR_NOT_INITIALIZED;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    uint32_t timeout =
        i2c_timeouts[i2c];
    i2c_result_t result;
    result = i2c_wait_bus_free(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_start(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_address(
        i2c_reg,
        device_addr,
        true,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_reg->CR1 &= ~I2C_CR1_ACK;
    i2c_clear_addr_flag(i2c_reg);
    i2c_send_stop(i2c_reg);
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_RXNE,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_reg->CR1 |= I2C_CR1_ACK;
        return result;
    }
    *data = (uint8_t)i2c_reg->DR;
    i2c_reg->CR1 |= I2C_CR1_ACK;
    return I2C_OK;
}
i2c_result_t i2c_write_byte(
    i2c_num_t i2c,
    uint16_t device_addr,
    uint8_t data)
{
    if (!is_valid_i2c(i2c) ||
        device_addr > 0x7FU)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    if (!i2c_initialized[i2c])
    {
        return I2C_ERROR_NOT_INITIALIZED;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    uint32_t timeout =
        i2c_timeouts[i2c];
    i2c_result_t result;
    result = i2c_wait_bus_free(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_start(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_address(
        i2c_reg,
        device_addr,
        false,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_clear_addr_flag(i2c_reg);
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_TXE,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_reg->DR = data;
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_BTF,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_send_stop(i2c_reg);
    return I2C_OK;
}
i2c_result_t i2c_read_reg(
    i2c_num_t i2c,
    uint16_t device_addr,
    uint8_t reg,
    uint8_t *data,
    uint16_t len)
{
    if (!is_valid_i2c(i2c) ||
        data == NULL ||
        len == 0U ||
        device_addr > 0x7FU)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    if (!i2c_initialized[i2c])
    {
        return I2C_ERROR_NOT_INITIALIZED;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    uint32_t timeout =
        i2c_timeouts[i2c];
    i2c_result_t result;
    result = i2c_wait_bus_free(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_start(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_address(
        i2c_reg,
        device_addr,
        false,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_clear_addr_flag(i2c_reg);
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_TXE,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_reg->DR = reg;
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_BTF,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    result = i2c_send_start(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    result = i2c_send_address(
        i2c_reg,
        device_addr,
        true,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    if (len == 1U)
    {
        i2c_reg->CR1 &= ~I2C_CR1_ACK;
        i2c_clear_addr_flag(i2c_reg);
        i2c_send_stop(i2c_reg);
        result = i2c_wait_for_flag(
            i2c_reg,
            I2C_SR1_RXNE,
            timeout
        );
        if (result == I2C_OK)
        {
            data[0] = (uint8_t)i2c_reg->DR;
        }
        i2c_reg->CR1 |= I2C_CR1_ACK;
        return result;
    }
    if (len == 2U)
    {
        i2c_reg->CR1 |= I2C_CR1_POS;
        i2c_reg->CR1 &= ~I2C_CR1_ACK;
        i2c_clear_addr_flag(i2c_reg);
        result = i2c_wait_for_flag(
            i2c_reg,
            I2C_SR1_BTF,
            timeout
        );
        if (result != I2C_OK)
        {
            i2c_send_stop(i2c_reg);
            i2c_reg->CR1 &= ~I2C_CR1_POS;
            i2c_reg->CR1 |= I2C_CR1_ACK;
            return result;
        }
        i2c_send_stop(i2c_reg);
        data[0] = (uint8_t)i2c_reg->DR;
        data[1] = (uint8_t)i2c_reg->DR;
        i2c_reg->CR1 &= ~I2C_CR1_POS;
        i2c_reg->CR1 |= I2C_CR1_ACK;
        return I2C_OK;
    }
    i2c_reg->CR1 |= I2C_CR1_ACK;
    i2c_clear_addr_flag(i2c_reg);
    for (uint16_t i = 0U; i < (len - 3U); i++)
    {
        result = i2c_wait_for_flag(
            i2c_reg,
            I2C_SR1_RXNE,
            timeout
        );
        if (result != I2C_OK)
        {
            i2c_send_stop(i2c_reg);
            return result;
        }
        data[i] =
            (uint8_t)i2c_reg->DR;
    }
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_BTF,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_reg->CR1 &= ~I2C_CR1_ACK;
    data[len - 3U] =
        (uint8_t)i2c_reg->DR;
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_BTF,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        i2c_reg->CR1 |= I2C_CR1_ACK;
        return result;
    }
    i2c_send_stop(i2c_reg);
    data[len - 2U] =
        (uint8_t)i2c_reg->DR;
    data[len - 1U] =
        (uint8_t)i2c_reg->DR;
    i2c_reg->CR1 |= I2C_CR1_ACK;
    return I2C_OK;
}
i2c_result_t i2c_write_reg(
    i2c_num_t i2c,
    uint16_t device_addr,
    uint8_t reg,
    const uint8_t *data,
    uint16_t len)
{
    if (!is_valid_i2c(i2c) ||
        data == NULL ||
        len == 0U ||
        device_addr > 0x7FU)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    if (!i2c_initialized[i2c])
    {
        return I2C_ERROR_NOT_INITIALIZED;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    uint32_t timeout =
        i2c_timeouts[i2c];
    i2c_result_t result;
    result = i2c_wait_bus_free(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_start(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_address(
        i2c_reg,
        device_addr,
        false,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_clear_addr_flag(i2c_reg);
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_TXE,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_reg->DR = reg;
    for (uint16_t i = 0U; i < len; i++)
    {
        result = i2c_wait_for_flag(
            i2c_reg,
            I2C_SR1_TXE,
            timeout
        );
        if (result != I2C_OK)
        {
            i2c_send_stop(i2c_reg);
            return result;
        }
        i2c_reg->DR = data[i];
    }
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_BTF,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_send_stop(i2c_reg);
    return I2C_OK;
}
i2c_result_t i2c_read_buffer(
    i2c_num_t i2c,
    uint16_t device_addr,
    uint8_t *data,
    uint16_t len)
{
    if (!is_valid_i2c(i2c) ||
        data == NULL ||
        len == 0U ||
        device_addr > 0x7FU)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    if (!i2c_initialized[i2c])
    {
        return I2C_ERROR_NOT_INITIALIZED;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    uint32_t timeout =
        i2c_timeouts[i2c];
    i2c_result_t result;
    result = i2c_wait_bus_free(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_start(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_address(
        i2c_reg,
        device_addr,
        true,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    if (len == 1U)
    {
        i2c_reg->CR1 &= ~I2C_CR1_ACK;
        i2c_clear_addr_flag(i2c_reg);
        i2c_send_stop(i2c_reg);
        result = i2c_wait_for_flag(
            i2c_reg,
            I2C_SR1_RXNE,
            timeout
        );
        if (result == I2C_OK)
        {
            data[0] =
                (uint8_t)i2c_reg->DR;
        }
        i2c_reg->CR1 |= I2C_CR1_ACK;
        return result;
    }
    i2c_reg->CR1 |= I2C_CR1_ACK;
    i2c_clear_addr_flag(i2c_reg);
    if (len == 2U)
    {
        i2c_reg->CR1 |= I2C_CR1_POS;
        i2c_reg->CR1 &= ~I2C_CR1_ACK;
        result = i2c_wait_for_flag(
            i2c_reg,
            I2C_SR1_BTF,
            timeout
        );
        if (result != I2C_OK)
        {
            i2c_send_stop(i2c_reg);
            i2c_reg->CR1 &= ~I2C_CR1_POS;
            i2c_reg->CR1 |= I2C_CR1_ACK;
            return result;
        }
        i2c_send_stop(i2c_reg);
        data[0] = (uint8_t)i2c_reg->DR;
        data[1] = (uint8_t)i2c_reg->DR;
        i2c_reg->CR1 &= ~I2C_CR1_POS;
        i2c_reg->CR1 |= I2C_CR1_ACK;
        return I2C_OK;
    }
    for (uint16_t i = 0U; i < (len - 3U); i++)
    {
        result = i2c_wait_for_flag(
            i2c_reg,
            I2C_SR1_RXNE,
            timeout
        );
        if (result != I2C_OK)
        {
            i2c_send_stop(i2c_reg);
            return result;
        }
        data[i] =
            (uint8_t)i2c_reg->DR;
    }
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_BTF,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_reg->CR1 &= ~I2C_CR1_ACK;
    data[len - 3U] =
        (uint8_t)i2c_reg->DR;
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_BTF,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        i2c_reg->CR1 |= I2C_CR1_ACK;
        return result;
    }
    i2c_send_stop(i2c_reg);
    data[len - 2U] =
        (uint8_t)i2c_reg->DR;
    data[len - 1U] =
        (uint8_t)i2c_reg->DR;
    i2c_reg->CR1 |= I2C_CR1_ACK;
    return I2C_OK;
}
i2c_result_t i2c_write_buffer(
    i2c_num_t i2c,
    uint16_t device_addr,
    const uint8_t *data,
    uint16_t len)
{
    if (!is_valid_i2c(i2c) ||
        data == NULL ||
        len == 0U ||
        device_addr > 0x7FU)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    if (!i2c_initialized[i2c])
    {
        return I2C_ERROR_NOT_INITIALIZED;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    uint32_t timeout =
        i2c_timeouts[i2c];
    i2c_result_t result;
    result = i2c_wait_bus_free(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_start(
        i2c_reg,
        timeout
    );
    if (result != I2C_OK)
    {
        return result;
    }
    result = i2c_send_address(
        i2c_reg,
        device_addr,
        false,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_clear_addr_flag(i2c_reg);
    for (uint16_t i = 0U; i < len; i++)
    {
        result = i2c_wait_for_flag(
            i2c_reg,
            I2C_SR1_TXE,
            timeout
        );
        if (result != I2C_OK)
        {
            i2c_send_stop(i2c_reg);
            return result;
        }
        i2c_reg->DR = data[i];
    }
    result = i2c_wait_for_flag(
        i2c_reg,
        I2C_SR1_BTF,
        timeout
    );
    if (result != I2C_OK)
    {
        i2c_send_stop(i2c_reg);
        return result;
    }
    i2c_send_stop(i2c_reg);
    return I2C_OK;
}
i2c_result_t i2c_device_ready(
    i2c_num_t i2c,
    uint16_t device_addr,
    uint8_t retries)
{
    if (!is_valid_i2c(i2c) ||
        device_addr > 0x7FU)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    if (!i2c_initialized[i2c])
    {
        return I2C_ERROR_NOT_INITIALIZED;
    }
    if (retries == 0U)
    {
        retries = 1U;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    uint32_t timeout =
        i2c_timeouts[i2c];
    for (uint8_t attempt = 0U;
         attempt < retries;
         attempt++)
    {
        i2c_result_t result;
        result = i2c_wait_bus_free(
            i2c_reg,
            timeout
        );
        if (result != I2C_OK)
        {
            continue;
        }
        result = i2c_send_start(
            i2c_reg,
            timeout
        );
        if (result != I2C_OK)
        {
            i2c_send_stop(i2c_reg);
            continue;
        }
        result = i2c_send_address(
            i2c_reg,
            device_addr,
            false,
            timeout
        );
        if (result == I2C_OK)
        {
            i2c_clear_addr_flag(i2c_reg);
            i2c_send_stop(i2c_reg);
            return I2C_OK;
        }
        i2c_send_stop(i2c_reg);
        if (result != I2C_ERROR_NACK_RECEIVED)
        {
            continue;
        }
    }
    return I2C_ERROR_DEVICE_NOT_READY;
}
static void i2c1_gpio_recovery_mode(void)
{
    GPIOB->MODER &= ~(
        (3UL << (6U * 2U)) |
        (3UL << (7U * 2U))
    );
    GPIOB->MODER |= (
        (1UL << (6U * 2U)) |
        (1UL << (7U * 2U))
    );
    GPIOB->OTYPER |= (
        (1UL << 6U) |
        (1UL << 7U)
    );
    GPIOB->BSRR =
        (1UL << 6U) |
        (1UL << 7U);
}
static void i2c1_gpio_restore(void)
{
    GPIOB->MODER &= ~(
        (3UL << (6U * 2U)) |
        (3UL << (7U * 2U))
    );
    GPIOB->MODER |= (
        (2UL << (6U * 2U)) |
        (2UL << (7U * 2U))
    );
    GPIOB->AFR[0] &= ~(
        (0xFUL << (6U * 4U)) |
        (0xFUL << (7U * 4U))
    );
    GPIOB->AFR[0] |= (
        (I2C_AF4 << (6U * 4U)) |
        (I2C_AF4 << (7U * 4U))
    );
}
i2c_result_t i2c_bus_recover(i2c_num_t i2c)
{
    if (!is_valid_i2c(i2c))
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    if (i2c != I2C_1)
    {
        return I2C_ERROR_INVALID_PARAM;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    i2c_reg->CR1 &= ~I2C_CR1_PE;
    i2c1_gpio_recovery_mode();
    systick_delay_ms(1U);
    for (uint8_t pulse = 0U;
         pulse < 9U;
         pulse++)
    {
        GPIOB->BSRR =
            (1UL << (6U + 16U));
        systick_delay_ms(1U);
        GPIOB->BSRR =
            (1UL << 6U);
        systick_delay_ms(1U);
        if ((GPIOB->IDR & (1UL << 7U)) != 0U)
        {
            break;
        }
    }
    GPIOB->BSRR =
        (1UL << (7U + 16U));
    systick_delay_ms(1U);
    GPIOB->BSRR =
        (1UL << 6U);
    systick_delay_ms(1U);
    GPIOB->BSRR =
        (1UL << 7U);
    systick_delay_ms(1U);
    i2c1_gpio_restore();
    i2c_reg->CR1 |= I2C_CR1_PE;
    return I2C_OK;
}
bool i2c_is_busy(i2c_num_t i2c)
{
    if (!is_valid_i2c(i2c))
    {
        return true;
    }
    if (!i2c_initialized[i2c])
    {
        return true;
    }
    I2C_TypeDef *i2c_reg =
        get_i2c_reg(i2c);
    return (
        (i2c_reg->SR2 & I2C_SR2_BUSY) != 0U
    );
}
void I2C1_EV_IRQHandler(void)
{
    volatile uint32_t sr1 = I2C1->SR1;
    volatile uint32_t sr2 = I2C1->SR2;
    (void)sr1;
    (void)sr2;
}
void I2C1_ER_IRQHandler(void)
{
    uint32_t sr1 = I2C1->SR1;
    if ((sr1 & I2C_SR1_BERR) != 0U)
    {
        I2C1->SR1 &= ~I2C_SR1_BERR;
    }
    if ((sr1 & I2C_SR1_ARLO) != 0U)
    {
        I2C1->SR1 &= ~I2C_SR1_ARLO;
    }
    if ((sr1 & I2C_SR1_AF) != 0U)
    {
        I2C1->SR1 &= ~I2C_SR1_AF;
    }
    if ((sr1 & I2C_SR1_OVR) != 0U)
    {
        I2C1->SR1 &= ~I2C_SR1_OVR;
    }
    if ((sr1 & I2C_SR1_TIMEOUT) != 0U)
    {
        I2C1->SR1 &= ~I2C_SR1_TIMEOUT;
    }
}
void I2C2_EV_IRQHandler(void)
{
    volatile uint32_t sr1 = I2C2->SR1;
    volatile uint32_t sr2 = I2C2->SR2;
    (void)sr1;
    (void)sr2;
}
void I2C2_ER_IRQHandler(void)
{
    uint32_t sr1 = I2C2->SR1;
    if ((sr1 & I2C_SR1_BERR) != 0U)
    {
        I2C2->SR1 &= ~I2C_SR1_BERR;
    }
    if ((sr1 & I2C_SR1_ARLO) != 0U)
    {
        I2C2->SR1 &= ~I2C_SR1_ARLO;
    }
    if ((sr1 & I2C_SR1_AF) != 0U)
    {
        I2C2->SR1 &= ~I2C_SR1_AF;
    }
    if ((sr1 & I2C_SR1_OVR) != 0U)
    {
        I2C2->SR1 &= ~I2C_SR1_OVR;
    }
    if ((sr1 & I2C_SR1_TIMEOUT) != 0U)
    {
        I2C2->SR1 &= ~I2C_SR1_TIMEOUT;
    }
}
void I2C3_EV_IRQHandler(void)
{
    volatile uint32_t sr1 = I2C3->SR1;
    volatile uint32_t sr2 = I2C3->SR2;
    (void)sr1;
    (void)sr2;
}
void I2C3_ER_IRQHandler(void)
{
    uint32_t sr1 = I2C3->SR1;
    if ((sr1 & I2C_SR1_BERR) != 0U)
    {
        I2C3->SR1 &= ~I2C_SR1_BERR;
    }
    if ((sr1 & I2C_SR1_ARLO) != 0U)
    {
        I2C3->SR1 &= ~I2C_SR1_ARLO;
    }
    if ((sr1 & I2C_SR1_AF) != 0U)
    {
        I2C3->SR1 &= ~I2C_SR1_AF;
    }
    if ((sr1 & I2C_SR1_OVR) != 0U)
    {
        I2C3->SR1 &= ~I2C_SR1_OVR;
    }
    if ((sr1 & I2C_SR1_TIMEOUT) != 0U)
    {
        I2C3->SR1 &= ~I2C_SR1_TIMEOUT;
    }
}
