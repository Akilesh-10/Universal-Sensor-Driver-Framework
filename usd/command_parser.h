#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    CMD_TYPE_UNKNOWN = 0,
    CMD_TYPE_SENSORS,
    CMD_TYPE_STATUS,
    CMD_TYPE_HEALTH,
    CMD_TYPE_READ,
    CMD_TYPE_LOGGER,
    CMD_TYPE_HELP,
    CMD_TYPE_CONFIG,
    CMD_TYPE_RESET
} command_type_t;

#define MAX_CMD_PARAMS 8
#define MAX_CMD_PARAM_LENGTH 32

typedef struct {
    command_type_t type;
    char command[32];
    char params[MAX_CMD_PARAMS][MAX_CMD_PARAM_LENGTH];
    uint8_t param_count;
    char raw_input[128];
} command_t;

typedef enum {
    CMD_OK = 0,
    CMD_ERROR_INVALID,
    CMD_ERROR_UNKNOWN_COMMAND,
    CMD_ERROR_INVALID_ARGS,
    CMD_ERROR_NOT_IMPLEMENTED
} command_result_t;

command_result_t command_parse(const char *input, command_t *cmd);
const char* cmd_type_string(command_type_t type);
command_result_t command_validate(const command_t *cmd);
bool command_is_type(const command_t *cmd, command_type_t expected);

#ifdef __cplusplus
}
#endif

#endif
