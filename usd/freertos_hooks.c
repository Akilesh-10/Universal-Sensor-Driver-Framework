#include "freertos_hooks.h"
#include "FreeRTOS.h"
#include "task.h"
#include "gpio.h"

#include <stdio.h>

static uint32_t idle_tick_count = 0;

void vApplicationIdleHook(void)
{
    idle_tick_count++;
    gpio_toggle(GPIO_PORT_D, GPIO_PIN_12);
}

void vApplicationTickHook(void)
{
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;

    printf("Stack overflow detected in task: %s\n", pcTaskName);

    __disable_irq();
    while (1) {
        gpio_toggle(GPIO_PORT_D, GPIO_PIN_12);

        for (volatile int i = 0; i < 100000; i++) {
            __NOP();
        }
    }
}

void vApplicationMallocFailedHook(void)
{
    printf("Malloc failed!\n");

    __disable_irq();
    while (1) {
        gpio_toggle(GPIO_PORT_D, GPIO_PIN_12);

        for (volatile int i = 0; i < 100000; i++) {
            __NOP();
        }
    }
}

uint32_t freertos_get_idle_tick_count(void)
{
    return idle_tick_count;
}
