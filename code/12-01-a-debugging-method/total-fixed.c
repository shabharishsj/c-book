#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char line[500] = "";
    long total = 0;
    long number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *semicolon = strchr(line, ';');

        number++;
        if (strchr(line, '\n') == NULL && !feof(stdin)) {
            fprintf(stderr, "line %ld is too long\n", number);
            return EXIT_FAILURE;
        }
        if (semicolon != NULL) {
            total += strtol(semicolon + 1, NULL, 10);
        }
    }
    printf("%ld\n", total);
    return EXIT_SUCCESS;
}
