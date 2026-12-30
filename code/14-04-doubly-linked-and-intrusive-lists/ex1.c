#include <stdio.h>
#include "list.h"

struct item {
    char name;
    struct link hook;
};

int main(void)
{
    struct item a = {.name = 'a'};
    struct item b = {.name = 'b'};
    struct item c = {.name = 'c'};
    struct link list;

    list_begin(&list);
    list_push_back(&list, &a.hook);
    list_push_front(&list, &b.hook);
    list_push_back(&list, &c.hook);
    list_remove(&a.hook);
    list_push_front(&list, &a.hook);
    for (struct link *l = list.prev; l != &list; l = l->prev) {
        printf("%c", container_of(l, struct item, hook)->name);
    }
    printf("\n");
    return 0;
}
