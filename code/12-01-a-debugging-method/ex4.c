#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_LINES 100
#define LINE_SIZE 200

static bool read_line(char *line)
{
    if (fgets(line, LINE_SIZE, stdin) == NULL) {
        return false;
    }
    line[strcspn(line, "\n")] = '\0';
    return true;
}

/* NULL stands for a missing line. */
static int report(int line, const char *expected, const char *got)
{
    int column = 0;

    if (expected != NULL && got != NULL) {
        while (expected[column] != '\0' && expected[column] == got[column]) {
            column++;
        }
    }
    printf("line %d, column %d\n", line, column + 1);
    printf("expected: %s\n", expected != NULL ? expected : "(nothing)");
    printf("got:      %s\n", got != NULL ? got : "(nothing)");
    return 1;
}

int main(void)
{
    static char expected[MAX_LINES][LINE_SIZE];
    char line[LINE_SIZE] = "";
    int count = 0;
    int number = 0;

    while (read_line(line) && strcmp(line, "---") != 0) {
        if (count < MAX_LINES) {
            strcpy(expected[count], line);
            count++;
        }
    }
    while (read_line(line)) {
        if (number == count) {
            return report(number + 1, NULL, line);
        }
        if (strcmp(expected[number], line) != 0) {
            return report(number + 1, expected[number], line);
        }
        number++;
    }
    if (number < count) {
        return report(number + 1, expected[number], NULL);
    }
    printf("equal\n");
    return 0;
}
