#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { WORDS = 32 };

static size_t area[WORDS];

static size_t size_of(size_t i)
{
    return area[i] / 2;
}

static bool is_used(size_t i)
{
    return area[i] % 2 == 1;
}

static void set_header(size_t i, size_t size, bool used)
{
    area[i] = size * 2 + (used ? 1 : 0);
}

void heap_start(void)
{
    set_header(0, WORDS, false);    /* one single, large, free block */
}

void *heap_malloc(size_t bytes)
{
    size_t need = 1 + (bytes + sizeof area[0] - 1) / sizeof area[0];

    if (bytes == 0 || bytes > sizeof area) {
        return NULL;
    }
    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        if (is_used(i) || size_of(i) < need) {
            continue;
        }

        size_t rest = size_of(i) - need;

        if (rest >= 2) {
            set_header(i + need, rest, false);    /* the rest stays free */
        } else {
            need += rest;                         /* too small for a block */
        }
        set_header(i, need, true);
        return &area[i + 1];
    }
    return NULL;
}

void heap_free(void *p)
{
    if (p == NULL) {
        return;
    }

    size_t *header = (size_t *)p - 1;
    size_t i = (size_t)(header - area);

    assert(is_used(i));
    set_header(i, size_of(i), false);

    /* join neighbours that are both free */
    for (i = 0; i < WORDS; i += size_of(i)) {
        while (!is_used(i) && i + size_of(i) < WORDS && !is_used(i + size_of(i))) {
            set_header(i, size_of(i) + size_of(i + size_of(i)), false);
        }
    }
}

/* One character per word: H is a header, # is used, . is free. */
void heap_show(const char *when)
{
    printf("%-12s ", when);
    for (size_t i = 0; i < WORDS; i += size_of(i)) {
        printf("H");
        for (size_t k = 1; k < size_of(i); k++) {
            printf("%c", is_used(i) ? '#' : '.');
        }
    }
    printf("\n");
}

int main(void)
{
    heap_start();
    heap_show("start");

    char *a = heap_malloc(24);
    char *b = heap_malloc(40);
    char *c = heap_malloc(8);

    assert(a != NULL && b != NULL && c != NULL);
    heap_show("a, b, c");

    strcpy(a, "still here");
    heap_free(b);
    heap_show("without b");

    char *d = heap_malloc(16);

    assert(d == b);
    heap_show("d fits in");

    heap_free(a);
    heap_free(d);
    heap_free(c);
    heap_show("all free");
    return 0;
}
