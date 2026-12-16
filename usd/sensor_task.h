#ifndef SENSOR_TASK_H
#define SENSOR_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "sensor_types.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SENSOR_TASK_STACK_SIZE 512
#define SENSOR_TASK_PRIORITY (tskIDLE_PRIORITY + 2)
#define SENSOR_TASK_PERIOD_MS 100

typedef enum {
    SENSOR_TASK_OK = 0,
    SENSOR_TASK_ERROR_NOT_INITIALIZED,
    SENSOR_TASK_ERROR_INVALID_PARAM,
    SENSOR_TASK_ERROR_SENSOR_FAIL
} sensor_task_result_t;

sensor_task_result_t sensor_task_init(void);
void sensor_task_entry(void *pvParameters);
sensor_task_result_t sensor_task_read_now(sensor_id_t sensor_id);
sensor_task_result_t sensor_task_get_last_data(sensor_id_t sensor_id);
bool sensor_task_is_running(void);
uint32_t sensor_task_get_exec_count(void);

#ifdef __cplusplus
}
#endif

#endif
