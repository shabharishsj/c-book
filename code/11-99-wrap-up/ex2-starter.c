#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[400] = "";
    char first[400];
    int errors = 0;
    int warnings = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (strstr(line, "warning") != NULL) {
            warnings++;
        }
        if (strstr(line, ": error: ") || strstr(line, "undefined reference")) {
            errors++;
            strcpy(first, line);
        }
    }
    printf("%d errors, %d warnings\n", errors, warnings);

    char name[100] = "";
    int row = 0;

    if (sscanf(first, "%s:%d:", name, &row) == 2) {
        printf("first: %s line %d, from the compiler\n", name, row);
    } else {
        sscanf(first, "undefined reference to '%99[^']'", name);
        printf("first: '%s' is missing, from the linker\n", name);
    }
    return errors;
}
