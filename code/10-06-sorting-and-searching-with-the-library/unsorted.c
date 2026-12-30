#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare(const void *key, const void *element)
{
    return strcmp(key, *(const char *const *)element);
}

int main(void)
{
    const char *const commands[] = {"start", "stop", "status", "help"};

    for (int i = 0; i < 4; i++) {
        printf("%-6s %s\n", commands[i],
               bsearch(commands[i], commands, 4, sizeof commands[0], compare)
               != NULL ? "found" : "NOT found");
    }
    return 0;
}
