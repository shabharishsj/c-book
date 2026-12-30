#ifndef LIST_H
#define LIST_H

#include <stdbool.h>
#include <stddef.h>

/* A ring of links. The sentinel is a link of its own. */
struct link {
    struct link *next;
    struct link *prev;
};

/* From the address of a member to the address of its structure. */
#define container_of(pointer, type, member) \
    ((type *)((char *)(pointer) - offsetof(type, member)))

static inline void list_begin(struct link *list)
{
    list->next = list;
    list->prev = list;
}

static inline bool list_is_empty(const struct link *list)
{
    return list->next == list;
}

/* Inserts n between two neighbours. */
static inline void link_between(struct link *n, struct link *before, struct link *after)
{
    n->prev = before;
    n->next = after;
    before->next = n;
    after->prev = n;
}

static inline void list_push_front(struct link *list, struct link *n)
{
    link_between(n, list, list->next);
}

static inline void list_push_back(struct link *list, struct link *n)
{
    link_between(n, list->prev, list);
}

/* Takes n out of its list, whichever it is. After that, n is a ring of its own. */
static inline void list_remove(struct link *n)
{
    n->prev->next = n->next;
    n->next->prev = n->prev;
    list_begin(n);
}

#endif
