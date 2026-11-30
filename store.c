#include <stdio.h>
#include <string.h>

#include "store.h"

int store_execute_command(const char *line)
{
    char command[16];

    if (sscanf(line, "%15s", command) != 1)
    {
        return 1;
    }

    if (strcmp(command, "QUIT") == 0)
    {
        puts("BYE");
        return 0;
    }

    /* shortcut: Only QUIT is implemented; add commands in later milestones. */
    return 1;
}
