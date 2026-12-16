#ifndef FREERTOS_HOOKS_H
#define FREERTOS_HOOKS_H

#include <stdint.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"

#ifdef __cplusplus
extern "C" {
#endif

void vApplicationIdleHook(void);

void vApplicationTickHook(void);

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);

void vApplicationMallocFailedHook(void);

void vApplicationTimeHook(void);

#ifdef __cplusplus
}
#endif

#endif
