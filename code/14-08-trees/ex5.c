#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct item {
    char *name;
    struct item *child;
    struct item *sibling;
};

/* The item with this name in the list, new at its end if necessary. NULL: no memory. */
static struct item *get_item(struct item **list, const char *name)
{
    struct item **arrow = list;

    while (*arrow != NULL && strcmp((*arrow)->name, name) != 0) {
        arrow = &(*arrow)->sibling;
    }
    if (*arrow == NULL) {
        struct item *i = malloc(sizeof *i);
        char *copy = malloc(strlen(name) + 1);

        if (i == NULL || copy == NULL) {
            free(i);
            free(copy);
            return NULL;
        }
        strcpy(copy, name);
        *i = (struct item){.name = copy};
        *arrow = i;
    }
    return *arrow;
}

static int count_files(const struct item *i)
{
    int files = 0;

    if (i->child == NULL) {
        return 1;
    }
    for (const struct item *c = i->child; c != NULL; c = c->sibling) {
        files += count_files(c);
    }
    return files;
}

static void show(const struct item *i, int level)
{
    for (; i != NULL; i = i->sibling) {
        printf("%*s%s", 4 * level, "", i->name);
        if (i->child != NULL) {
            printf("/ (%d)", count_files(i));
        }
        printf("\n");
        show(i->child, level + 1);
    }
}

static void free_all(struct item *i)
{
    while (i != NULL) {
        struct item *next = i->sibling;

        free_all(i->child);
        free(i->name);
        free(i);
        i = next;
    }
}

int main(void)
{
    struct item *top = NULL;
    char line[100] = "";
    bool ok = true;

    while (ok && fgets(line, sizeof line, stdin) != NULL) {
        struct item **list = &top;

        for (char *part = strtok(line, "/\n"); part != NULL; part = strtok(NULL, "/\n")) {
            struct item *i = get_item(list, part);

            if (i == NULL) {
                ok = false;
                break;
            }
            list = &i->child;
        }
    }
    if (ok) {
        show(top, 0);
    }
    free_all(top);
    return ok ? 0 : 1;
}
