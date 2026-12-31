#include <stdio.h>
#include <string.h>

#define MAX_COLUMNS 80

/* Returns how many problems this line has. */
static int check_line(const char *line, int number)
{
    size_t length = strlen(line);
    int problems = 0;

    if (strchr(line, '\t') != NULL) {
        printf("%d: tab\n", number);
        problems++;
    }
    if (length > 0 && (line[length - 1] == ' ' || line[length - 1] == '\t')) {
        printf("%d: space at the end\n", number);
        problems++;
    }
    if (length > MAX_COLUMNS) {
        printf("%d: too long (%zu)\n", number, length);
        problems++;
    }
    return problems;
}

int main(void)
{
    char line[1000];
    int problems = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        line[strcspn(line, "\n")] = '\0';
        problems += check_line(line, number);
    }
    printf("%d problems\n", problems);
    return problems == 0 ? 0 : 1;
}
