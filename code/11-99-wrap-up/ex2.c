#include <stdio.h>
#include <string.h>

static const char missing[] = "undefined reference to ";

static void print_first(const char *line)
{
    char name[100] = "";
    int row = 0;
    const char *place = strstr(line, missing);

    if (place != NULL) {
        sscanf(place + strlen(missing), "'%99[^']'", name);
        printf("first: '%s' is missing, from the linker\n", name);
    } else if (sscanf(line, "%99[^:]:%d:", name, &row) == 2) {
        printf("first: %s line %d, from the compiler\n", name, row);
    } else {
        printf("first: %s", line);
    }
}

int main(void)
{
    char line[400] = "";
    char first[400] = "";
    int errors = 0;
    int warnings = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (strstr(line, ": warning: ") != NULL) {
            warnings++;
        }
        if (strstr(line, ": error: ") != NULL || strstr(line, missing) != NULL) {
            if (errors == 0) {
                strcpy(first, line);
            }
            errors++;
        }
    }
    printf("%d errors, %d warnings\n", errors, warnings);
    if (errors == 0) {
        printf("nothing to repair\n");
        return 0;
    }
    print_first(first);
    return 1;
}
