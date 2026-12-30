#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int write_target(void)
{
    FILE *file = fopen("target.txt", "w");

    if (file == NULL) {
        return 1;
    }
    fprintf(file, "%.1f\n", 21.5);
    return fclose(file) == 0 ? 0 : 1;
}

static int read_target(void)
{
    FILE *file = fopen("target.txt", "r");
    char line[40] = "";
    char *end = NULL;

    if (file == NULL || fgets(line, sizeof line, file) == NULL) {
        return 1;
    }
    fclose(file);
    line[strcspn(line, "\n")] = '\0';

    double x = strtod(line, &end);

    printf("read: %g, left over [%s]\n", x, end);
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2 || setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    return strcmp(argv[1], "write") == 0 ? write_target() : read_target();
}
