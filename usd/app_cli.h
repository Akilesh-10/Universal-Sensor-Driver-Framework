#ifndef APP_CLI_H
#define APP_CLI_H

#include <stdint.h>
#include <stdbool.h>
#include "command_parser.h"
#include "uart.h"
#include "sensor_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CLI_TASK_STACK_SIZE  1024
#define CLI_TASK_PRIORITY    (tskIDLE_PRIORITY + 1)
#define CLI_PROMPT           "sensor> "
#define CLI_MAX_INPUT_LEN    128
#define CLI_MAX_OUTPUT_LEN   1024

typedef enum {
    APP_CLI_OK = 0,
    APP_CLI_ERROR_NOT_INITIALIZED,
    APP_CLI_ERROR_INVALID_PARAM,
    APP_CLI_ERROR_UART_FAIL,
    APP_CLI_ERROR_UNKNOWN_COMMAND
} app_cli_result_t;

app_cli_result_t app_cli_init(void);
void cli_task_entry(void *pvParameters);

void cli_process_command(const command_t *cmd, char *response, uint32_t response_size);
void cli_print_banner(char *response, uint32_t response_size);
void cli_print_status(char *response, uint32_t response_size);
void cli_print_health(char *response, uint32_t response_size);
void cli_print_sensors(char *response, uint32_t response_size);
void cli_print_usage(char *response, uint32_t response_size);
void cli_read_sensor(const char *sensor_name, char *response, uint32_t response_size);
void cli_print_logger_status(char *response, uint32_t response_size);

#ifdef __cplusplus
}
#endif

#endif
