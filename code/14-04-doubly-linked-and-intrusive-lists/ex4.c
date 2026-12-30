#include <stdio.h>
#include <string.h>
#include "list.h"

enum { PAGES = 3 };

struct page {
    char name[21];
    struct link hook;
};

static struct page *find(const struct link *used, const char *name)
{
    for (struct link *l = used->next; l != used; l = l->next) {
        struct page *p = container_of(l, struct page, hook);

        if (strcmp(p->name, name) == 0) {
            return p;
        }
    }
    return NULL;
}

int main(void)
{
    static struct page pages[PAGES];
    struct link used;
    struct link unused;
    char name[21] = "";

    list_begin(&used);
    list_begin(&unused);
    for (int i = 0; i < PAGES; i++) {
        list_push_back(&unused, &pages[i].hook);
    }
    while (scanf("%20s", name) == 1) {
        struct page *p = find(&used, name);

        if (p != NULL) {
            printf("hit\n");
        } else if (!list_is_empty(&unused)) {
            p = container_of(unused.next, struct page, hook);
            printf("miss\n");
        } else {
            p = container_of(used.prev, struct page, hook);
            printf("miss, out: %s\n", p->name);
        }
        strcpy(p->name, name);
        list_remove(&p->hook);
        list_push_front(&used, &p->hook);
    }
    for (struct link *l = used.next; l != &used; l = l->next) {
        printf("%s%s", container_of(l, struct page, hook)->name, l->next != &used ? " " : "\n");
    }
    return 0;
}
