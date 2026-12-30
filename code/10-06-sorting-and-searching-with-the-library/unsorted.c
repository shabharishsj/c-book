#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare(const void *key, const void *element)
{
    const char *const *command = element;

    return strcmp(key, *command);
}

int main(void)
{
    const char *const commands[] = {"start", "stop", "status", "help"};

    for (int i = 0; i < 4; i++) {
        const void *found = bsearch(commands[i], commands, 4,
                                    sizeof commands[0], compare);

        printf("%-6s %s\n", commands[i], found != NULL ? "found" : "NOT found");
    }
    return 0;
}
