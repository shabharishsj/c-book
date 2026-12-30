#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The time in the next word of the line, or -1. */
static long next_time(void)
{
    const char *word = strtok(NULL, " \n");

    return word == NULL ? -1 : strtol(word, NULL, 10);
}

/* Hands back whether the object file must be built. */
static bool check(const char *object)
{
    long built = next_time();
    const char *source = NULL;

    if (built <= 0) {
        printf("%s: build (missing)\n", object);
        return true;
    }
    while ((source = strtok(NULL, " \n")) != NULL) {
        if (next_time() > built) {
            printf("%s: build (newer: %s)\n", object, source);
            return true;
        }
    }
    printf("%s: up to date\n", object);
    return false;
}

int main(void)
{
    char line[202] = "";
    bool link = false;

    while (fgets(line, sizeof line, stdin) != NULL) {
        const char *object = strtok(line, " \n");

        if (object != NULL && check(object)) {
            link = true;
        }
    }
    printf("%s\n", link ? "link" : "nothing to do");
    return 0;
}
