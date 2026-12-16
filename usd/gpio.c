#include "gpio.h"
#include <stddef.h>

static GPIO_TypeDef* const gpio_ports[] = {
    GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF, GPIOG, GPIOH, GPIOI
};

static bool is_valid_port(gpio_port_t port)
{
    return (port <= GPIO_PORT_I);
}

static bool is_valid_pin(gpio_pin_t pin)
{
    return (pin <= GPIO_PIN_15);
}

static GPIO_TypeDef* get_gpio_reg(gpio_port_t port)
{
    if (!is_valid_port(port)) {
        return NULL;
    }
    return gpio_ports[port];
}

static void gpio_set_mode(GPIO_TypeDef *gpio, gpio_pin_t pin, gpio_mode_t mode)
{
    gpio->MODER &= ~(0x3U << (pin * 2));
    gpio->MODER |= ((mode & 0x3U) << (pin * 2));
}

static void gpio_set_output_type(GPIO_TypeDef *gpio, gpio_pin_t pin, gpio_output_type_t type)
{
    if (type == GPIO_OUTPUT_OPEN_DRAIN) {
        gpio->OTYPER |= (1U << pin);
    } else {
        gpio->OTYPER &= ~(1U << pin);
    }
}

static void gpio_set_pull(GPIO_TypeDef *gpio, gpio_pin_t pin, gpio_pull_t pull)
{
    gpio->PUPDR &= ~(0x3U << (pin * 2));
    gpio->PUPDR |= ((pull & 0x3U) << (pin * 2));
}

static void gpio_set_speed(GPIO_TypeDef *gpio, gpio_pin_t pin, gpio_speed_t speed)
{
    gpio->OSPEEDR &= ~(0x3U << (pin * 2));
    gpio->OSPEEDR |= ((speed & 0x3U) << (pin * 2));
}

static void gpio_set_alternate(GPIO_TypeDef *gpio, gpio_pin_t pin, gpio_af_t af)
{
    uint32_t reg_index = (pin < 8) ? 0 : 1;
    uint32_t shift = (pin % 8) * 4;

    gpio->AFR[reg_index] &= ~(0xFU << shift);
    gpio->AFR[reg_index] |= ((uint32_t)af << shift);
}

void gpio_init_subsystem(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
}

void gpio_enable_clock(gpio_port_t port)
{
    if (!is_valid_port(port)) {
        return;
    }

    switch (port) {
        case GPIO_PORT_A:
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
            break;
        case GPIO_PORT_B:
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
            break;
        case GPIO_PORT_C:
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
            break;
        case GPIO_PORT_D:
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
            break;
        case GPIO_PORT_E:
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN;
            break;
        case GPIO_PORT_F:
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOFEN;
            break;
        case GPIO_PORT_G:
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOGEN;
            break;
        case GPIO_PORT_H:
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOHEN;
            break;
        case GPIO_PORT_I:
            RCC->AHB1ENR |= RCC_AHB1ENR_GPIOIEN;
            break;
        default:
            break;
    }

    __asm__("nop");
    __asm__("nop");
    __asm__("nop");
}

gpio_result_t gpio_configure(const gpio_config_t *config)
{
    if (config == NULL) {
        return GPIO_ERROR_NULL;
    }

    if (!is_valid_port(config->port)) {
        return GPIO_ERROR_INVALID_PORT;
    }

    if (!is_valid_pin(config->pin)) {
        return GPIO_ERROR_INVALID_PIN;
    }

    GPIO_TypeDef *gpio = get_gpio_reg(config->port);
    if (gpio == NULL) {
        return GPIO_ERROR_INVALID_PORT;
    }

    gpio_enable_clock(config->port);
    gpio_set_mode(gpio, config->pin, config->mode);

    if (config->mode == GPIO_MODE_OUTPUT || config->mode == GPIO_MODE_ALTERNATE) {
        gpio_set_output_type(gpio, config->pin, config->output_type);
    } else {
        gpio_set_output_type(gpio, config->pin, GPIO_OUTPUT_PUSH_PULL);
    }

    gpio_set_pull(gpio, config->pin, config->pull);
    gpio_set_speed(gpio, config->pin, config->speed);

    if (config->mode == GPIO_MODE_ALTERNATE) {
        gpio_set_alternate(gpio, config->pin, config->alternative);
    }

    if (config->mode == GPIO_MODE_OUTPUT) {
        if (config->initial_value) {
            gpio->BSRR = (1U << config->pin);
        } else {
            gpio->BSRR = (1U << (config->pin + 16));
        }
    }

    return GPIO_OK;
}

gpio_result_t gpio_read(gpio_port_t port, gpio_pin_t pin, gpio_state_t *state)
{
    if (state == NULL) {
        return GPIO_ERROR_NULL;
    }

    GPIO_TypeDef *gpio = get_gpio_reg(port);
    if (gpio == NULL) {
        return GPIO_ERROR_INVALID_PORT;
    }

    if (!is_valid_pin(pin)) {
        return GPIO_ERROR_INVALID_PIN;
    }

    *state = (gpio->IDR & (1U << pin)) ? GPIO_STATE_HIGH : GPIO_STATE_LOW;
    return GPIO_OK;
}

gpio_result_t gpio_write(gpio_port_t port, gpio_pin_t pin, gpio_state_t state)
{
    GPIO_TypeDef *gpio = get_gpio_reg(port);
    if (gpio == NULL) {
        return GPIO_ERROR_INVALID_PORT;
    }

    if (!is_valid_pin(pin)) {
        return GPIO_ERROR_INVALID_PIN;
    }

    if (state == GPIO_STATE_HIGH) {
        gpio->BSRR = (1U << pin);
    } else {
        gpio->BSRR = (1U << (pin + 16));
    }

    return GPIO_OK;
}

gpio_result_t gpio_toggle(gpio_port_t port, gpio_pin_t pin)
{
    GPIO_TypeDef *gpio = get_gpio_reg(port);
    if (gpio == NULL) {
        return GPIO_ERROR_INVALID_PORT;
    }

    if (!is_valid_pin(pin)) {
        return GPIO_ERROR_INVALID_PIN;
    }

    if (gpio->ODR & (1U << pin)) {
        gpio->BSRR = (1U << (pin + 16));
    } else {
        gpio->BSRR = (1U << pin);
    }

    return GPIO_OK;
}

gpio_state_t gpio_get_state(gpio_port_t port, gpio_pin_t pin)
{
    GPIO_TypeDef *gpio = get_gpio_reg(port);
    if (gpio == NULL) {
        return GPIO_STATE_LOW;
    }

    return (gpio->IDR & (1U << pin)) ? GPIO_STATE_HIGH : GPIO_STATE_LOW;
}
