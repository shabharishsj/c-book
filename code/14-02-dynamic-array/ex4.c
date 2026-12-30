#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct list {
    char **items;
    size_t count;
    size_t capacity;
};

static bool insert(struct list *list, size_t place, const char *text)
{
    if (list->count == list->capacity) {
        size_t capacity = list->capacity == 0 ? 8 : list->capacity * 2;
        char **items = realloc(list->items, capacity * sizeof *items);

        if (items == NULL) {
            return false;
        }
        list->items = items;
        list->capacity = capacity;
    }

    char *copy = malloc(strlen(text) + 1);

    if (copy == NULL) {
        return false;
    }
    strcpy(copy, text);
    memmove(&list->items[place + 1], &list->items[place],
            (list->count - place) * sizeof *list->items);
    list->items[place] = copy;
    list->count++;
    return true;
}

static void remove_at(struct list *list, size_t place)
{
    free(list->items[place]);
    list->count--;
    memmove(&list->items[place], &list->items[place + 1],
            (list->count - place) * sizeof *list->items);
}

static void show(const struct list *list)
{
    if (list->count == 0) {
        printf("nothing to do\n");
    }
    for (size_t i = 0; i < list->count; i++) {
        printf("%zu. %s\n", i + 1, list->items[i]);
    }
}

int main(void)
{
    struct list list = {0};
    char line[100] = "";
    bool ok = true;

    while (ok && fgets(line, sizeof line, stdin) != NULL) {
        int number = 0;

        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "add ", 4) == 0) {
            ok = insert(&list, list.count, line + 4);
        } else if (strncmp(line, "first ", 6) == 0) {
            ok = insert(&list, 0, line + 6);
        } else if (sscanf(line, "done %d", &number) == 1) {
            if (number >= 1 && (size_t)number <= list.count) {
                remove_at(&list, (size_t)number - 1);
            } else {
                printf("no task %d\n", number);
            }
        } else if (strcmp(line, "list") == 0) {
            show(&list);
        }
    }
    while (list.count > 0) {
        remove_at(&list, list.count - 1);
    }
    free(list.items);
    return ok ? 0 : 1;
}
