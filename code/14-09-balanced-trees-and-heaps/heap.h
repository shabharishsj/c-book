#ifndef HEAP_H
#define HEAP_H

#include <stdbool.h>

enum { HEAP_ROOM = 100 };

/* The smallest value first. Begin with: struct heap h = {.count = 0}; */
struct heap {
    int items[HEAP_ROOM];
    int count;
};

static inline void heap_swap(int *a, int *b)
{
    int help = *a;

    *a = *b;
    *b = help;
}

/* false if it is full */
static inline bool heap_put(struct heap *h, int value)
{
    if (h->count == HEAP_ROOM) {
        return false;
    }

    int i = h->count++;

    h->items[i] = value;
    while (i > 0 && h->items[i] < h->items[(i - 1) / 2]) {
        heap_swap(&h->items[i], &h->items[(i - 1) / 2]);
        i = (i - 1) / 2;
    }
    return true;
}

/* Takes out the smallest one. false if it is empty. */
static inline bool heap_take(struct heap *h, int *value)
{
    if (h->count == 0) {
        return false;
    }
    *value = h->items[0];
    h->items[0] = h->items[--h->count];
    for (int i = 0;;) {
        int smallest = i;

        for (int child = 2 * i + 1; child <= 2 * i + 2; child++) {
            if (child < h->count && h->items[child] < h->items[smallest]) {
                smallest = child;
            }
        }
        if (smallest == i) {
            return true;
        }
        heap_swap(&h->items[i], &h->items[smallest]);
        i = smallest;
    }
}

#endif
