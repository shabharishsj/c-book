#include <stdio.h>
#include "list.h"

static int list_length(const struct link *list)
{
    /* your code here */
    (void)list;
    return -1;
}

static bool list_is_intact(const struct link *list)
{
    /* your code here */
    (void)list;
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
