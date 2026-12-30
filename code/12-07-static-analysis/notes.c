#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct note {
    char *text;
    int lines;
};

struct note *note_load(const char *name)
{
    FILE *file = fopen(name, "r");
    char line[100] = "";

    if (file == NULL) {
        return NULL;
    }

    struct note *n = malloc(sizeof *n);

    n->lines = 0;
    n->text = malloc(1000);
    if (n->text == NULL) {
        free(n);
        return NULL;
    }
    n->text[0] = '\0';
    while (fgets(line, sizeof line, file) != NULL) {
        strncat(n->text, line, 999 - strlen(n->text));
        n->lines++;
    }
    fclose(file);
    return n;
}

int note_average(struct note *n)
{
    if (n->lines = 0) {
        return 0;
    }
    return (int)strlen(n->text) / n->lines;
}
