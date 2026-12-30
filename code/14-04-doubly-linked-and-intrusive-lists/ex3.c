#include <stdio.h>
#include "list.h"

struct item {
    int value;
    struct link hook;
};

static void remove_even(struct link *list)
{
    for (struct link *l = list->next, *next; l != list; l = next) {
        next = l->next;
        if (container_of(l, struct item, hook)->value % 2 == 0) {
            list_remove(l);
        }
    }
}

int main(void)
{
    struct item items[6];
    struct link list;

    list_begin(&list);
    for (int i = 0; i < 6; i++) {
        items[i].value = i + 1;
        list_push_back(&list, &items[i].hook);
    }
    remove_even(&list);
    for (struct link *l = list.next; l != &list; l = l->next) {
        printf("%d ", container_of(l, struct item, hook)->value);
    }
    printf("\n");
    return 0;
}
