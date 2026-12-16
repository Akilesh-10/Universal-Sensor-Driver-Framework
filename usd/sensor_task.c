#include "sensor_task.h"
#include "sensor_framework.h"
#include "sensor_registry.h"
#include "sensor_scheduler.h"
#include "data_logger.h"
#include "systick.h"
#include "uart.h"

#include <stdio.h>
#include <stdbool.h>

static TaskHandle_t sensor_task_handle = NULL;
static bool sensor_task_running = false;
static uint32_t sensor_task_exec_count = 0U;
static uint32_t sensor_task_last_run = 0U;

extern SemaphoreHandle_t g_sensor_data_mutex;

static void sensor_task_print_data(
    sensor_id_t sensor_id,
    const sensor_data_t *data)
{
    char buffer[256];

    if (data == NULL) {
        return;
    }

    switch (sensor_id) {
        case SENSOR_ID_BMP280:
            snprintf(
                buffer,
                sizeof(buffer),
                "\r\n"
                "[BMP280]\r\n"
                "Temperature : %.2f C\r\n"
                "Pressure    : %.2f hPa\r\n",
                data->data.temperature,
                data->data.pressure
            );
            break;

        case SENSOR_ID_INA219:
            snprintf(
                buffer,
                sizeof(buffer),
                "\r\n"
                "[INA219]\r\n"
                "Voltage     : %.2f V\r\n"
                "Current     : %.2f mA\r\n"
                "Power       : %.2f mW\r\n",
                data->data.voltage,
                data->data.current,
                data->data.power
            );
            break;

        case SENSOR_ID_MPU6050:
            snprintf(
                buffer,
                sizeof(buffer),
                "\r\n"
                "[MPU6050]\r\n"
                "Accel X     : %.2f g\r\n"
                "Accel Y     : %.2f g\r\n"
                "Accel Z     : %.2f g\r\n",
                data->data.axes.x.value,
                data->data.axes.y.value,
                data->data.axes.z.value
            );
            break;

        default:
            snprintf(
                buffer,
                sizeof(buffer),
                "\r\n"
                "[SENSOR %d]\r\n"
                "Value       : %.2f\r\n",
                (int)sensor_id,
                data->data.raw_value
            );
            break;
    }

    uart_puts(UART_3, buffer);
}

sensor_task_result_t sensor_task_init(void)
{
    if (sensor_task_handle != NULL) {
        return SENSOR_TASK_OK;
    }

    if (xTaskCreate(
            sensor_task_entry,
            "SensorTask",
            SENSOR_TASK_STACK_SIZE,
            NULL,
            SENSOR_TASK_PRIORITY,
            &sensor_task_handle) != pdPASS) {
        sensor_task_handle = NULL;
        return SENSOR_TASK_ERROR_INVALID_PARAM;
    }

    sensor_task_running = true;
    return SENSOR_TASK_OK;
}

void sensor_task_entry(void *pvParameters)
{
    (void)pvParameters;

    TickType_t last_wake_time = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(SENSOR_TASK_PERIOD_MS);

    uart_puts(UART_3, "\r\n[SENSOR TASK] Started\r\n");

    while (1) {
        sensor_id_t sensor_id = SENSOR_ID_INVALID;

        scheduled_sensor_t *scheduled =
            sensor_scheduler_get_next_due(&sensor_id);

        if ((scheduled != NULL) &&
            (sensor_id != SENSOR_ID_INVALID)) {
            if ((g_sensor_data_mutex != NULL) &&
                (xSemaphoreTake(
                    g_sensor_data_mutex,
                    pdMS_TO_TICKS(100)) == pdTRUE)) {
                sensor_data_t data;

                sensor_status_t status =
                    sensor_framework_read(sensor_id, &data);

                if (status == SENSOR_STATUS_OK) {
                    data_logger_log_measurement(&data);
                    sensor_task_print_data(sensor_id, &data);
                } else {
                    uart_puts(UART_3, "\r\n[SENSOR ERROR] Read failed\r\n");
                }

                xSemaphoreGive(g_sensor_data_mutex);
                sensor_scheduler_update_schedule(sensor_id);
                sensor_task_exec_count++;
            }
        }

        sensor_task_last_run = systick_get_ms();

        vTaskDelayUntil(&last_wake_time, period);
    }
}

sensor_task_result_t sensor_task_read_now(sensor_id_t sensor_id)
{
    if (!sensor_task_running) {
        return SENSOR_TASK_ERROR_NOT_INITIALIZED;
    }

    if (sensor_id == SENSOR_ID_INVALID) {
        return SENSOR_TASK_ERROR_SENSOR_FAIL;
    }

    if (g_sensor_data_mutex == NULL) {
        return SENSOR_TASK_ERROR_SENSOR_FAIL;
    }

    if (xSemaphoreTake(
            g_sensor_data_mutex,
            pdMS_TO_TICKS(100)) != pdTRUE) {
        return SENSOR_TASK_ERROR_SENSOR_FAIL;
    }

    sensor_data_t data;
    sensor_status_t status = sensor_framework_read(sensor_id, &data);

    if (status == SENSOR_STATUS_OK) {
        data_logger_log_measurement(&data);
        sensor_task_print_data(sensor_id, &data);
    }

    xSemaphoreGive(g_sensor_data_mutex);

    if (status != SENSOR_STATUS_OK) {
        return SENSOR_TASK_ERROR_SENSOR_FAIL;
    }

    return SENSOR_TASK_OK;
}

sensor_task_result_t sensor_task_get_last_data(sensor_id_t sensor_id)
{
    if (!sensor_task_running) {
        return SENSOR_TASK_ERROR_NOT_INITIALIZED;
    }

    if (!sensor_registry_exists(sensor_id)) {
        return SENSOR_TASK_ERROR_SENSOR_FAIL;
    }

    return SENSOR_TASK_OK;
}

bool sensor_task_is_running(void)
{
    return sensor_task_running && (sensor_task_handle != NULL);
}

uint32_t sensor_task_get_exec_count(void)
{
    return sensor_task_exec_count;
}
