#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool read_line(char *line, size_t size, bool *cut)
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

/* Is text a whole number from low to high, with nothing but spaces around it? */
bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long n = strtol(text, &end, 10);

    if (end == text || errno == ERANGE) {
        return false;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0' || n < low || n > high) {
        return false;
    }
    *result = (int)n;
    return true;
}

/* Asks until the answer is right. Hands back false at the end of the input. */
bool read_int(const char *question, int low, int high, int *result)
{
    char line[64] = "";
    bool cut = false;

    for (;;) {
        printf("%s (%d to %d): ", question, low, high);
        if (!read_line(line, sizeof line, &cut)) {
            return false;
        }
        if (!cut && parse_int(line, low, high, result)) {
            return true;
        }
        printf("Please type a whole number from %d to %d.\n", low, high);
    }
}

int main(void)
{
    int age = 0;

    if (!read_int("Your age", 0, 125, &age)) {
        printf("\nNo input.\n");
        return 1;
    }
    printf("Next year, you will be %d.\n", age + 1);
    return 0;
}
