#include <stdckdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct list {
    int *items;
    size_t count;
};

/* Changes the number of elements. With 0, the memory is freed.
   false if there is not enough memory: then nothing has changed. */
[[nodiscard]] static bool resize(struct list *list, size_t count)
{
    size_t bytes = 0;

    if (count == 0) {
        free(list->items);
        *list = (struct list){};
        return true;
    }
    if (ckd_mul(&bytes, count, sizeof *list->items)) {
        return false;
    }

    int *items = realloc(list->items, bytes);

    if (items == nullptr) {
        return false;
    }
    for (size_t i = list->count; i < count; i++) {
        items[i] = 0;
    }
    list->items = items;
    list->count = count;
    return true;
}

static void show(const struct list *list)
{
    if (list->count == 0) {
        printf("empty\n");
        return;
    }
    for (size_t i = 0; i < list->count; i++) {
        printf("%d ", list->items[i]);
    }
    printf("\n");
}

int main(void)
{
    struct list list = {};
    char line[80] = {};

    while (fgets(line, sizeof line, stdin) != nullptr) {
        size_t place = 0;
        int value = 0;

        if (sscanf(line, "size %zu", &place) == 1) {
            if (!resize(&list, place)) {
                printf("no memory\n");
            }
        } else if (sscanf(line, "set %zu %d", &place, &value) == 2) {
            if (place < list.count) {
                list.items[place] = value;
            } else {
                printf("no such place\n");
            }
        } else if (strncmp(line, "show", 4) == 0) {
            show(&list);
        }
    }
    free(list.items);
    return 0;
}
