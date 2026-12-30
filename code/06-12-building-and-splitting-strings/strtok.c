#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[] = "red;green;;blue";

    for (char *field = strtok(line, ";"); field != NULL; field = strtok(NULL, ";")) {
        printf("[%s]\n", field);
    }
    printf("line is now: [%s]\n", line);
    return 0;
}
