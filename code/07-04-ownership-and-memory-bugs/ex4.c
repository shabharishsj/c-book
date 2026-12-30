#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void split_free(char **fields, size_t count)
{
    if (fields == NULL) {
        return;
    }
    for (size_t i = 0; i < count; i++) {
        free(fields[i]);
    }
    free(fields);
}

/* The caller must give the result to split_free. */
char **split(const char *line, char separator, size_t *count)
{
    size_t n = 1;

    for (const char *p = line; *p != '\0'; p++) {
        n += *p == separator ? 1 : 0;
    }

    char **fields = calloc(n, sizeof *fields);

    if (fields == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < n; i++) {
        const char *end = strchr(line, separator);
        size_t length = end != NULL ? (size_t)(end - line) : strlen(line);

        fields[i] = malloc(length + 1);
        if (fields[i] == NULL) {
            split_free(fields, n);
            return NULL;
        }
        memcpy(fields[i], line, length);
        fields[i][length] = '\0';
        line = end != NULL ? end + 1 : line + length;
    }
    *count = n;
    return fields;
}

int main(void)
{
    const char *lines[] = {"red;green;;blue", ""};

    for (int k = 0; k < 2; k++) {
        size_t count = 0;
        char **fields = split(lines[k], ';', &count);

        if (fields == NULL) {
            return 1;
        }
        printf("%zu:", count);
        for (size_t i = 0; i < count; i++) {
            printf(" [%s]", fields[i]);
        }
        printf("\n");
        split_free(fields, count);
    }
    return 0;
}
