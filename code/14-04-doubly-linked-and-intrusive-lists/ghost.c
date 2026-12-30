#include <stdio.h>
#include <stdlib.h>
#include "list.h"

struct item {
    int value;
    struct link hook;
};

int main(void)
{
    struct link list;
    struct item last = {.value = 2};
    struct item *first = malloc(sizeof *first);

    if (first == NULL) {
        return 1;
    }
    first->value = 1;
    list_begin(&list);
    list_push_back(&list, &first->hook);
    list_push_back(&list, &last.hook);

    free(first);                        /* BROKEN - do not copy */
    list_remove(&last.hook);
    printf("%d\n", list_is_empty(&list));
    return 0;
}
