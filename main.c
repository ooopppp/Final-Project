#include <stdio.h>

#include "store.h"

int main(void)
{
    /* 128 input characters, optional CRLF, and the string terminator. */
    char line[131];

    Store store;
    store_init(&store); 


    while (fgets(line, sizeof line, stdin) != NULL) 
    {
        if (!store_execute_command(&store, line)) 
        {
            break;
        }
    }

    store_free(&store);

    return 0;
}
