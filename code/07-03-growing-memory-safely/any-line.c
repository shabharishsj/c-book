#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Reads a line of any length, without its new line. The caller must free it.
   NULL at the end of the input, or if there is no memory. */
char *read_long_line(void)
{
    size_t capacity = 16;
    size_t used = 0;
    char *line = malloc(capacity);

    if (line == NULL) {
        return NULL;
    }
    while (fgets(line + used, (int)(capacity - used), stdin) != NULL) {
        used += strlen(line + used);
        if (used > 0 && line[used - 1] == '\n') {
            line[used - 1] = '\0';
            return line;
        }

        char *larger = capacity > 100000000 ? NULL : realloc(line, capacity * 2);

        if (larger == NULL) {
            free(line);
            return NULL;
        }
        line = larger;
        capacity *= 2;
    }
    if (used > 0) {
        return line;    /* the last line had no new line */
    }
    free(line);
    return NULL;
}

int main(void)
{
    char *line = read_long_line();

    while (line != NULL) {
        printf("%zu characters\n", strlen(line));
        free(line);
        line = read_long_line();
    }
    return 0;
}
