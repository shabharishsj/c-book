#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char line[32] = "";
    long total = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *semicolon = strchr(line, ';');

        if (semicolon != NULL) {
            total += strtol(semicolon + 1, NULL, 10);
        }
    }
    printf("%ld\n", total);
    return 0;
}
