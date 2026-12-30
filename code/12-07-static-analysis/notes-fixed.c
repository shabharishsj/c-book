#include "notes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { TEXT_SIZE = 1000 };

struct note *note_load(const char *name)
{
    char line[100] = "";
    size_t used = 0;
    FILE *file = fopen(name, "r");
    struct note *n = malloc(sizeof *n);
    char *text = malloc(TEXT_SIZE);

    if (file == NULL || n == NULL || text == NULL) {
        goto failed;
    }
    text[0] = '\0';
    n->lines = 0;
    while (fgets(line, sizeof line, file) != NULL) {
        size_t length = strlen(line);

        if (length >= TEXT_SIZE - used) {
            goto failed;                /* too large, and not cut off */
        }
        if (used == 0 || text[used - 1] == '\n') {
            n->lines++;                 /* a new line begins here */
        }
        memcpy(text + used, line, length + 1);
        used += length;
    }
    n->text = text;
    fclose(file);
    return n;

failed:
    free(text);
    free(n);
    if (file != NULL) {
        fclose(file);
    }
    return NULL;
}

int note_average(const struct note *n)
{
    if (n->lines == 0) {
        return 0;
    }
    return (int)strlen(n->text) / n->lines;
}

void note_free(struct note *n)
{
    if (n != NULL) {
        free(n->text);
        free(n);
    }
}
