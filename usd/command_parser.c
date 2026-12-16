#include "command_parser.h"
#include <string.h>
#include <stdlib.h>

typedef struct {
    const char *name;
    command_type_t type;
} command_entry_t;

static const command_entry_t command_table[] = {
    {"sensors", CMD_TYPE_SENSORS},
    {"status", CMD_TYPE_STATUS},
    {"health", CMD_TYPE_HEALTH},
    {"read", CMD_TYPE_READ},
    {"logger", CMD_TYPE_LOGGER},
    {"help", CMD_TYPE_HELP},
    {"config", CMD_TYPE_CONFIG},
    {"reset", CMD_TYPE_RESET},
    {NULL, CMD_TYPE_UNKNOWN}
};

static void to_lowercase(char *str)
{
    if (str == NULL) {
        return;
    }

    for (size_t i = 0; str[i]; i++) {
        if (str[i] >= 'A' && str[i] <= 'Z') {
            str[i] = str[i] + 32;
        }
    }
}

static void trim_whitespace(char *str)
{
    if (str == NULL) {
        return;
    }

    char *start = str;
    char *end;

    while (*start == ' ' || *start == '\t') {
        start++;
    }

    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }

    end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t')) {
        *end = '\0';
        end--;
    }
}

command_result_t command_parse(const char *input, command_t *cmd)
{
    if (input == NULL || cmd == NULL) {
        return CMD_ERROR_INVALID;
    }

    if (strlen(input) >= sizeof(cmd->raw_input)) {
        return CMD_ERROR_INVALID;
    }

    strncpy(cmd->raw_input, input, sizeof(cmd->raw_input) - 1);
    cmd->raw_input[sizeof(cmd->raw_input) - 1] = '\0';

    char input_copy[128];
    strncpy(input_copy, input, sizeof(input_copy) - 1);
    input_copy[sizeof(input_copy) - 1] = '\0';

    char *token = strtok(input_copy, " \t\r\n");
    if (token == NULL) {
        cmd->type = CMD_TYPE_UNKNOWN;
        memset(cmd->command, 0, sizeof(cmd->command));
        cmd->param_count = 0;
        return CMD_ERROR_UNKNOWN_COMMAND;
    }

    to_lowercase(token);
    strncpy(cmd->command, token, sizeof(cmd->command) - 1);
    cmd->command[sizeof(cmd->command) - 1] = '\0';

    cmd->type = CMD_TYPE_UNKNOWN;
    for (int i = 0; command_table[i].name != NULL; i++) {
        if (strcmp(cmd->command, command_table[i].name) == 0) {
            cmd->type = command_table[i].type;
            break;
        }
    }

    cmd->param_count = 0;
    while ((token = strtok(NULL, " \t\r\n")) != NULL &&
           cmd->param_count < MAX_CMD_PARAMS) {
        strncpy(cmd->params[cmd->param_count], token, MAX_CMD_PARAM_LENGTH - 1);
        cmd->params[cmd->param_count][MAX_CMD_PARAM_LENGTH - 1] = '\0';
        to_lowercase(cmd->params[cmd->param_count]);
        cmd->param_count++;
    }

    return CMD_OK;
}

const char* cmd_type_string(command_type_t type)
{
    for (int i = 0; command_table[i].name != NULL; i++) {
        if (command_table[i].type == type) {
            return command_table[i].name;
        }
    }

    return "UNKNOWN";
}

command_result_t command_validate(const command_t *cmd)
{
    if (cmd == NULL) {
        return CMD_ERROR_INVALID;
    }

    if (cmd->type == CMD_TYPE_UNKNOWN) {
        return CMD_ERROR_UNKNOWN_COMMAND;
    }

    switch (cmd->type) {
        case CMD_TYPE_READ:
            if (cmd->param_count == 0) {
                return CMD_ERROR_INVALID_ARGS;
            }
            break;

        default:
            break;
    }

    return CMD_OK;
}

bool command_is_type(const command_t *cmd, command_type_t expected)
{
    if (cmd == NULL) {
        return false;
    }

    return (cmd->type == expected);
}
