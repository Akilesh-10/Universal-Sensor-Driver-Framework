#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f407xx.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    GPIO_PORT_A = 0,
    GPIO_PORT_B,
    GPIO_PORT_C,
    GPIO_PORT_D,
    GPIO_PORT_E,
    GPIO_PORT_F,
    GPIO_PORT_G,
    GPIO_PORT_H,
    GPIO_PORT_I
} gpio_port_t;

typedef enum {
    GPIO_PIN_0 = 0,
    GPIO_PIN_1,
    GPIO_PIN_2,
    GPIO_PIN_3,
    GPIO_PIN_4,
    GPIO_PIN_5,
    GPIO_PIN_6,
    GPIO_PIN_7,
    GPIO_PIN_8,
    GPIO_PIN_9,
    GPIO_PIN_10,
    GPIO_PIN_11,
    GPIO_PIN_12,
    GPIO_PIN_13,
    GPIO_PIN_14,
    GPIO_PIN_15
} gpio_pin_t;

typedef enum {
    GPIO_MODE_INPUT = 0,
    GPIO_MODE_OUTPUT,
    GPIO_MODE_ALTERNATE,
    GPIO_MODE_ANALOG
} gpio_mode_t;

typedef enum {
    GPIO_OUTPUT_PUSH_PULL = 0,
    GPIO_OUTPUT_OPEN_DRAIN
} gpio_output_type_t;

typedef enum {
    GPIO_NO_PULL = 0,
    GPIO_PULL_UP,
    GPIO_PULL_DOWN
} gpio_pull_t;

typedef enum {
    GPIO_SPEED_LOW = 0,
    GPIO_SPEED_MEDIUM,
    GPIO_SPEED_FAST,
    GPIO_SPEED_HIGH
} gpio_speed_t;

typedef enum {
    GPIO_AF0 = 0,
    GPIO_AF1,
    GPIO_AF2,
    GPIO_AF3,
    GPIO_AF4,
    GPIO_AF5,
    GPIO_AF6,
    GPIO_AF7,
    GPIO_AF8,
    GPIO_AF9,
    GPIO_AF10,
    GPIO_AF11,
    GPIO_AF12,
    GPIO_AF13,
    GPIO_AF14,
    GPIO_AF15
} gpio_af_t;

typedef enum {
    GPIO_STATE_LOW = 0,
    GPIO_STATE_HIGH
} gpio_state_t;

typedef struct {
    gpio_port_t port;
    gpio_pin_t pin;
    gpio_mode_t mode;
    gpio_output_type_t output_type;
    gpio_pull_t pull;
    gpio_speed_t speed;
    gpio_af_t alternative;
    bool initial_value;
} gpio_config_t;

typedef enum {
    GPIO_OK = 0,
    GPIO_ERROR_INVALID_PORT,
    GPIO_ERROR_INVALID_PIN,
    GPIO_ERROR_NULL,
    GPIO_ERROR_NOT_INITIALIZED
} gpio_result_t;

void gpio_init_subsystem(void);
void gpio_enable_clock(gpio_port_t port);
gpio_result_t gpio_configure(const gpio_config_t *config);
gpio_result_t gpio_read(gpio_port_t port, gpio_pin_t pin, gpio_state_t *state);
gpio_result_t gpio_write(gpio_port_t port, gpio_pin_t pin, gpio_state_t state);
gpio_result_t gpio_toggle(gpio_port_t port, gpio_pin_t pin);
gpio_state_t gpio_get_state(gpio_port_t port, gpio_pin_t pin);

#ifdef __cplusplus
}
#endif

#endif
