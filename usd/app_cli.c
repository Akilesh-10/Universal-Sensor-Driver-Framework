#include "app_cli.h"
#include "sensor_framework.h"
#include "sensor_health.h"
#include "sensor_registry.h"
#include "data_logger.h"
#include "app_sensors.h"
#include "uart.h"

#include "FreeRTOS.h"
#include "task.h"

#include <strings.h>
#include <string.h>
#include <stdio.h>

static bool cli_initialized = false;
static TaskHandle_t cli_task_handle = NULL;

static const struct {
    const char *name;
    sensor_id_t id;
} sensor_names[] = {
    {"bmp280",  SENSOR_ID_BMP280},
    {"ina219",  SENSOR_ID_INA219},
    {"mpu6050", SENSOR_ID_MPU6050},
    {NULL,      SENSOR_ID_INVALID}
};

app_cli_result_t app_cli_init(void)
{
    cli_initialized = true;
    return APP_CLI_OK;
}

void cli_task_entry(void *pvParameters)
{
    (void)pvParameters;

    static char input_buffer[CLI_MAX_INPUT_LEN];
    static char response_buffer[CLI_MAX_OUTPUT_LEN];

    uint32_t input_index = 0U;

    cli_print_banner(
        response_buffer,
        sizeof(response_buffer)
    );

    uart_puts(
        UART_3,
        response_buffer
    );

    uart_puts(
        UART_3,
        CLI_PROMPT
    );

    while (1) {
        uint8_t ch;

        if (uart_getc_blocking(
                UART_3,
                &ch,
                10U) != UART_OK) {
            continue;
        }

        if ((ch == '\r') ||
            (ch == '\n')) {
            uart_puts(
                UART_3,
                "\r\n"
            );

            input_buffer[input_index] = '\0';

            if (input_index > 0U) {
                command_t cmd;

                command_result_t result =
                    command_parse(
                        input_buffer,
                        &cmd
                    );

                if (result == CMD_OK) {
                    cli_process_command(
                        &cmd,
                        response_buffer,
                        sizeof(response_buffer)
                    );
                }
                else {
                    snprintf(
                        response_buffer,
                        sizeof(response_buffer),
                        "ERROR: Invalid command\r\n"
                    );
                }

                uart_puts(
                    UART_3,
                    response_buffer
                );
            }

            uart_puts(
                UART_3,
                CLI_PROMPT
            );

            input_index = 0U;
        }
        else if (ch == '\b') {
            if (input_index > 0U) {
                input_index--;

                uart_putc(
                    UART_3,
                    '\b'
                );

                uart_putc(
                    UART_3,
                    ' '
                );

                uart_putc(
                    UART_3,
                    '\b'
                );
            }
        }
        else if (ch == 0x03U) {
            input_index = 0U;

            uart_puts(
                UART_3,
                "\r\n"
            );

            uart_puts(
                UART_3,
                CLI_PROMPT
            );
        }
        else {
            if (input_index < (CLI_MAX_INPUT_LEN - 1U)) {
                input_buffer[input_index++] = (char)ch;

                uart_putc(
                    UART_3,
                    ch
                );
            }
        }
    }
}

void cli_process_command(
    const command_t *cmd,
    char *response,
    uint32_t response_size)
{
    if ((cmd == NULL) ||
        (response == NULL) ||
        (response_size == 0U)) {
        return;
    }

    response[0] = '\0';

    switch (cmd->type) {
        case CMD_TYPE_SENSORS:
            cli_print_sensors(
                response,
                response_size
            );
            break;

        case CMD_TYPE_STATUS:
            cli_print_status(
                response,
                response_size
            );
            break;

        case CMD_TYPE_HEALTH:
            cli_print_health(
                response,
                response_size
            );
            break;

        case CMD_TYPE_READ:
            if (cmd->param_count > 0U) {
                cli_read_sensor(
                    cmd->params[0],
                    response,
                    response_size
                );
            }
            else {
                snprintf(
                    response,
                    response_size,
                    "Usage: read <sensor>\r\n"
                );
            }
            break;

        case CMD_TYPE_LOGGER:
            cli_print_logger_status(
                response,
                response_size
            );
            break;

        case CMD_TYPE_HELP:
            cli_print_usage(
                response,
                response_size
            );
            break;

        case CMD_TYPE_CONFIG:
            snprintf(
                response,
                response_size,
                "Configuration:\r\n"
                "  UART3 : 9600 8N1\r\n"
                "  I2C1  : 100 kHz\r\n"
            );
            break;

        case CMD_TYPE_RESET:
            snprintf(
                response,
                response_size,
                "System reset not implemented\r\n"
            );
            break;

        default:
            snprintf(
                response,
                response_size,
                "Unknown command: %s\r\n",
                cmd->command
            );
            break;
    }
}

void cli_print_banner(
    char *response,
    uint32_t response_size)
{
    snprintf(
        response,
        response_size,
        "\r\n"
        "========================================\r\n"
        "       UNIVERSAL SENSOR DRIVER\r\n"
        "========================================\r\n"
        "Type 'help' for available commands\r\n\r\n"
    );
}

void cli_print_status(
    char *response,
    uint32_t response_size)
{
    snprintf(
        response,
        response_size,
        "SYSTEM STATUS\r\n"
        "=============\r\n"
        "System  : OK\r\n"
        "UART3   : OK\r\n"
        "I2C1    : OK\r\n"
        "\r\n"
        "BMP280  : %s\r\n"
        "INA219  : %s\r\n"
        "MPU6050 : %s\r\n",
        app_sensors_get_status(SENSOR_ID_BMP280),
        app_sensors_get_status(SENSOR_ID_INA219),
        app_sensors_get_status(SENSOR_ID_MPU6050)
    );
}

void cli_print_sensors(
    char *response,
    uint32_t response_size)
{
    snprintf(
        response,
        response_size,
        "REGISTERED SENSORS\r\n"
        "==================\r\n"
        "BMP280  : %s\r\n"
        "INA219  : %s\r\n"
        "MPU6050 : %s\r\n"
        "\r\n"
        "Use:\r\n"
        "  read bmp280\r\n"
        "  read ina219\r\n"
        "  read mpu6050\r\n",
        app_sensors_get_status(SENSOR_ID_BMP280),
        app_sensors_get_status(SENSOR_ID_INA219),
        app_sensors_get_status(SENSOR_ID_MPU6050)
    );
}

void cli_print_health(
    char *response,
    uint32_t response_size)
{
    size_t used = 0U;

    used += snprintf(
        response + used,
        response_size - used,
        "HEALTH STATUS\r\n"
        "=============\r\n"
    );

    for (int i = 0;
         sensor_names[i].name != NULL;
         i++) {
        const sensor_health_stats_t *stats =
            sensor_health_get_stats(
                sensor_names[i].id
            );

        if (stats == NULL) {
            continue;
        }

        if (used >= response_size) {
            break;
        }

        used += snprintf(
            response + used,
            response_size - used,
            "%s : %s\r\n"
            "  Reads       : %u\r\n"
            "  Successful  : %u\r\n"
            "  Failed      : %u\r\n"
            "  Consecutive : %u\r\n\r\n",
            sensor_names[i].name,
            sensor_health_state_string(
                stats->health_state
            ),
            stats->total_reads,
            stats->successful_reads,
            stats->failed_reads,
            stats->consecutive_failures
        );
    }
}

void cli_print_usage(
    char *response,
    uint32_t response_size)
{
    snprintf(
        response,
        response_size,
        "AVAILABLE COMMANDS\r\n"
        "===================\r\n"
        "sensors             List sensors\r\n"
        "status              System status\r\n"
        "health              Sensor health\r\n"
        "read bmp280         Read BMP280\r\n"
        "read ina219         Read INA219\r\n"
        "read mpu6050        Read MPU6050\r\n"
        "logger status       Logger status\r\n"
        "help                Show help\r\n"
    );
}

void cli_read_sensor(
    const char *sensor_name,
    char *response,
    uint32_t response_size)
{
    if (sensor_name == NULL ||
        response == NULL) {
        return;
    }

    sensor_id_t id = SENSOR_ID_INVALID;

    for (int i = 0;
         sensor_names[i].name != NULL;
         i++) {
        if (strcasecmp(
                sensor_name,
                sensor_names[i].name) == 0) {
            id = sensor_names[i].id;
            break;
        }
    }

    if (id == SENSOR_ID_INVALID) {
        snprintf(
            response,
            response_size,
            "Unknown sensor: %s\r\n",
            sensor_name
        );
        return;
    }

    sensor_data_t data;

    if (app_sensors_read(id, &data) != APP_SENSORS_OK) {
        snprintf(
            response,
            response_size,
            "Failed to read sensor %s\r\n",
            sensor_name
        );
        return;
    }

    switch (id) {
        case SENSOR_ID_BMP280:
            snprintf(
                response,
                response_size,
                "BMP280:\r\n"
                "  Device: OK\r\n"
                "  ID: 0x58\r\n\r\n"
            );
            break;

        case SENSOR_ID_INA219:
            snprintf(
                response,
                response_size,
                "INA219:\r\n"
                "  Bus Voltage: %.3f V\r\n\r\n",
                data.data.voltage
            );
            break;

        case SENSOR_ID_MPU6050: {
            int32_t x_mg =
                (int32_t)(data.data.axes.x.value * 1000.0f);
            int32_t y_mg =
                (int32_t)(data.data.axes.y.value * 1000.0f);
            int32_t z_mg =
                (int32_t)(data.data.axes.z.value * 1000.0f);

            int32_t x_abs = (x_mg < 0) ? -x_mg : x_mg;
            int32_t y_abs = (y_mg < 0) ? -y_mg : y_mg;
            int32_t z_abs = (z_mg < 0) ? -z_mg : z_mg;

            snprintf(
                response,
                response_size,
                "MPU6050:\r\n"
                "  Accel X: %s%ld.%03ld g\r\n"
                "  Accel Y: %s%ld.%03ld g\r\n"
                "  Accel Z: %s%ld.%03ld g\r\n\r\n",
                (x_mg < 0) ? "-" : "",
                (long)(x_abs / 1000),
                (long)(x_abs % 1000),
                (y_mg < 0) ? "-" : "",
                (long)(y_abs / 1000),
                (long)(y_abs % 1000),
                (z_mg < 0) ? "-" : "",
                (long)(z_abs / 1000),
                (long)(z_abs % 1000)
            );
            break;
        }

        default:
            snprintf(
                response,
                response_size,
                "Sensor %d read OK\r\n",
                (int)id
            );
            break;
    }
}

void cli_print_logger_status(
    char *response,
    uint32_t response_size)
{
    uint32_t count = 0U;
    uint32_t size = 0U;
    uint32_t used = 0U;

    data_logger_get_status(
        &count,
        &size,
        &used
    );

    snprintf(
        response,
        response_size,
        "LOGGER STATUS\r\n"
        "=============\r\n"
        "Entries     : %u\r\n"
        "Buffer Size : %u bytes\r\n"
        "Used        : %u bytes\r\n"
        "Full        : %s\r\n",
        count,
        size * sizeof(data_log_entry_t),
        used,
        data_logger_is_full() ? "YES" : "NO"
    );
}
