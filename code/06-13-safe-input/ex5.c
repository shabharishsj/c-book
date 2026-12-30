#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool read_line(char *line, size_t size, bool *cut)
{
    *cut = false;
    if (fgets(line, (int)size, stdin) == NULL) {
        return false;
    }

    char *end = strchr(line, '\n');

    if (end != NULL) {
        *end = '\0';
        return true;
    }

    int c = getchar();

    while (c != '\n' && c != EOF) {
        *cut = true;
        c = getchar();
    }
    return true;
}

static void skip_spaces(const char **position)
{
    while (isspace((unsigned char)**position)) {
        *position += 1;
    }
}

/* Reads an int at *position, and moves behind it and the spaces that follow. */
static bool take_int(const char **position, int *value)
{
    char *end = NULL;

    errno = 0;
    long n = strtol(*position, &end, 10);

    if (end == *position || errno == ERANGE || n < INT_MIN || n > INT_MAX) {
        return false;
    }
    *value = (int)n;
    *position = end;
    skip_spaces(position);
    return true;
}

static void calculate(const char *line)
{
    const char *p = line;
    int a = 0;
    int b = 0;
    long long result = 0;

    if (!take_int(&p, &a) || *p == '\0' || strchr("+-*/", *p) == NULL) {
        printf("cannot read this\n");
        return;
    }

    char sign = *p;

    p++;
    if (!take_int(&p, &b) || *p != '\0') {
        printf("cannot read this\n");
        return;
    }
    if (sign == '/' && b == 0) {
        printf("division by zero\n");
        return;
    }

    switch (sign) {
    case '+':
        result = (long long)a + b;
        break;
    case '-':
        result = (long long)a - b;
        break;
    case '*':
        result = (long long)a * b;
        break;
    default:
        result = (long long)a / b;
        break;
    }

    if (result < INT_MIN || result > INT_MAX) {
        printf("overflow\n");
    } else {
        printf("%lld\n", result);
    }
}

int main(void)
{
    char line[100] = "";
    bool cut = false;

    while (read_line(line, sizeof line, &cut) && line[0] != '\0') {
        if (cut) {
            printf("cannot read this\n");
        } else {
            calculate(line);
        }
    }
    return 0;
}
