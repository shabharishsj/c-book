#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define COUNT(list) (sizeof (list) / sizeof (list)[0])

static const char *const linker_texts[] = {
    "undefined reference to",
    "multiple definition of",
    "cannot find -l",
};

static const char *const kinds[] = {"error:", "fatal error:", "warning:"};

static bool starts_with(const char *text, const char *start)
{
    return strncmp(text, start, strlen(start)) == 0;
}

static bool is_linker(const char *line)
{
    for (size_t i = 0; i < COUNT(linker_texts); i++) {
        if (strstr(line, linker_texts[i]) != NULL) {
            return true;
        }
    }
    return false;
}

/* NAME:LINE:COLUMN: KIND: ... Stores the name and the line. */
static bool is_compiler(const char *line, char name[100], int *row)
{
    int column = 0;
    int used = 0;

    if (sscanf(line, "%99[^:]:%d:%d: %n", name, row, &column, &used) != 3
        || used == 0) {
        return false;
    }
    for (size_t i = 0; i < COUNT(kinds); i++) {
        if (starts_with(line + used, kinds[i])) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    char line[1000] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[100] = "";
        int row = 0;

        if (starts_with(line, "gcc: ")) {
            printf("the command\n");
        } else if (is_linker(line)) {
            printf("the linker\n");
        } else if (is_compiler(line, name, &row)) {
            printf("the compiler, %s line %d\n", name, row);
        } else {
            printf("nobody\n");
        }
    }
    return 0;
}
