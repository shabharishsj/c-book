#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct int_list {
    int *items;         /* owned by the list */
    size_t count;
    size_t capacity;
};

bool int_list_add(struct int_list *list, int value)
{
    if (list->count == list->capacity) {
        size_t capacity = list->capacity == 0 ? 4 : list->capacity * 2;

        if (capacity > SIZE_MAX / sizeof *list->items) {
            return false;
        }

        int *larger = realloc(list->items, capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        list->items = larger;
        list->capacity = capacity;
    }
    list->items[list->count] = value;
    list->count++;
    return true;
}

void int_list_free(struct int_list *list)
{
    free(list->items);
    *list = (struct int_list){0};
}

int main(void)
{
    struct int_list squares = {0};

    for (int i = 1; i <= 6; i++) {
        if (!int_list_add(&squares, i * i)) {
            int_list_free(&squares);
            return 1;
        }
    }
    for (size_t i = 0; i < squares.count; i++) {
        printf("%d ", squares.items[i]);
    }
    printf("\n");
    int_list_free(&squares);
    return 0;
}
