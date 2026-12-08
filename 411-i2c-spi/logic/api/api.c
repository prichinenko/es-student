#include "api.h"
#include "api-commands.h"

#include <stdio.h>
#include <string.h>

void api_handle(const command_t *command)
{
    if (command->truncated)
    {
        puts("error: command longer than 63 characters or 4 arguments");
        return;
    }

    for (uint32_t i = 0; i < api_commands_count; ++i)
    {
        if (strcmp(command->name, api_commands[i].name) == 0)
        {
            if (api_commands[i].callback != NULL)
            {
                api_commands[i].callback(command);
            }
            return;
        }
    }

    printf("error: unknown command '%s', try help\n", command->name);
}