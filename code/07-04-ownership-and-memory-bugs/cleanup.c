#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Prints text turned round, three times. Hands back false if there is no memory. */
bool print_three_times(const char *text)
{
    bool ok = false;
    size_t length = strlen(text);
    char *reversed = NULL;
    char *line = NULL;

    reversed = malloc(length + 1);
    if (reversed == NULL) {
        goto cleanup;
    }
    for (size_t i = 0; i < length; i++) {
        reversed[i] = text[length - 1 - i];
    }
    reversed[length] = '\0';

    line = malloc(3 * length + 1);
    if (line == NULL) {
        goto cleanup;
    }
    snprintf(line, 3 * length + 1, "%s%s%s", reversed, reversed, reversed);
    printf("%s\n", line);
    ok = true;

cleanup:
    free(line);
    free(reversed);
    return ok;
}

int main(void)
{
    return print_three_times("ton") ? 0 : 1;
}
