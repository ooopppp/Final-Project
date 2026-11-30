#ifndef STORE_H
#define STORE_H

/* Returns 0 after QUIT; returns 1 to keep reading commands. */
int store_execute_command(const char *line);

#endif
