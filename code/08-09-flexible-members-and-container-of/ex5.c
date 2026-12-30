#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#define container_of(pointer, type, member) \
    ((type *)((char *)(pointer) - offsetof(type, member)))

struct link {
    struct link *next;
};

struct book {
    const char *title;
    struct link all;
    struct link lent;
};

static void list_push(struct link **first, struct link *l)
{
    l->next = *first;
    *first = l;
}

static bool list_remove(struct link **first, struct link *l)
{
    for (struct link **p = first; *p != NULL; p = &(*p)->next) {
        if (*p == l) {
            *p = l->next;
            l->next = NULL;
            return true;
        }
    }
    return false;
}

static void test_remove(void)
{
    struct link a = {NULL};
    struct link b = {NULL};
    struct link c = {NULL};
    struct link *first = NULL;

    list_push(&first, &a);
    list_push(&first, &b);
    assert(!list_remove(&first, &c));
    assert(list_remove(&first, &a) && first == &b && b.next == NULL);
    assert(list_remove(&first, &b) && first == NULL);
    assert(!list_remove(&first, &b));
}

int main(void)
{
    static struct book emma = {.title = "Emma"};
    static struct book dracula = {.title = "Dracula"};
    static struct book moby = {.title = "Moby"};
    static struct book ulysses = {.title = "Ulysses"};
    struct link *all = NULL;
    struct link *lent = NULL;

    test_remove();

    list_push(&all, &emma.all);
    list_push(&all, &dracula.all);
    list_push(&all, &moby.all);
    list_push(&all, &ulysses.all);

    list_push(&lent, &dracula.lent);
    list_push(&lent, &moby.lent);
    list_push(&lent, &emma.lent);
    list_remove(&lent, &moby.lent);

    printf("all: ");
    for (struct link *l = all; l != NULL; l = l->next) {
        printf(" %s", container_of(l, struct book, all)->title);
    }
    printf("\nlent:");
    for (struct link *l = lent; l != NULL; l = l->next) {
        printf(" %s", container_of(l, struct book, lent)->title);
    }
    printf("\n");
    return 0;
}
