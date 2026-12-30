#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define container_of(pointer, type, member) \
    ((type *)((char *)(pointer) - offsetof(type, member)))

struct link {
    struct link *next;
};

struct line {
    struct link link;
    size_t length;
    char text[];
};

static bool line_push(struct link **first, const char *text, size_t length)
{
    struct line *line = malloc(sizeof *line + length + 1);

    if (line == NULL) {
        return false;
    }
    line->length = length;
    memcpy(line->text, text, length);
    line->text[length] = '\0';
    line->link.next = *first;
    *first = &line->link;
    return true;
}

int main(void)
{
    struct link *first = NULL;
    char buffer[257] = "";
    size_t lines = 0;
    size_t characters = 0;
    bool ok = true;

    while (ok && fgets(buffer, sizeof buffer, stdin) != NULL) {
        ok = line_push(&first, buffer, strcspn(buffer, "\n"));
    }

    while (first != NULL) {
        struct line *line = container_of(first, struct line, link);

        first = first->next;
        printf("%s\n", line->text);
        lines++;
        characters += line->length;
        free(line);
    }
    printf("%zu lines, %zu characters\n", lines, characters);
    return ok ? 0 : 1;
}
