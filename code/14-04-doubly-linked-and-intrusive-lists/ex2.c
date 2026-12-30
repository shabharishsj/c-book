#include <stdio.h>
#include "list.h"

static int list_length(const struct link *list)
{
    int length = 0;

    for (const struct link *l = list->next; l != list; l = l->next) {
        length++;
    }
    return length;
}

static bool list_is_intact(const struct link *list)
{
    const struct link *l = list;

    do {
        if (l->next->prev != l) {
            return false;
        }
        l = l->next;
    } while (l != list);
    return true;
}

int main(void)
{
    struct link list;
    struct link a;
    struct link b;

    list_begin(&list);
    printf("%d %d\n", list_length(&list), list_is_intact(&list));
    list_push_back(&list, &a);
    list_push_back(&list, &b);
    printf("%d %d\n", list_length(&list), list_is_intact(&list));
    b.prev = &list;
    printf("%d %d\n", list_length(&list), list_is_intact(&list));
    return 0;
}
