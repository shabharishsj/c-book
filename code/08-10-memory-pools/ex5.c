#include <assert.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { PER_CHUNK = 100 };

struct free_block {
    struct free_block *next;
};

struct chunk {
    struct chunk *next;
    alignas(max_align_t) unsigned char bytes[];
};

struct pool {
    struct free_block *first;
    struct chunk *chunks;
    size_t block_size;
};

static bool pool_init(struct pool *p, size_t block_size)
{
    const size_t align = alignof(max_align_t);

    if (block_size == 0 || block_size > (SIZE_MAX - sizeof(struct chunk)) / PER_CHUNK - align) {
        return false;
    }
    /* a multiple of the alignment is always large enough for a pointer */
    *p = (struct pool){.block_size = (block_size + align - 1) / align * align};
    return true;
}

static void pool_put(struct pool *p, void *block)
{
    struct free_block *b = block;

    if (b != NULL) {
        b->next = p->first;
        p->first = b;
    }
}

static bool pool_grow(struct pool *p)
{
    struct chunk *c = malloc(sizeof *c + PER_CHUNK * p->block_size);

    if (c == NULL) {
        return false;
    }
    c->next = p->chunks;
    p->chunks = c;
    for (size_t i = 0; i < PER_CHUNK; i++) {
        pool_put(p, c->bytes + i * p->block_size);
    }
    return true;
}

static void *pool_get(struct pool *p)
{
    if (p->first == NULL && !pool_grow(p)) {
        return NULL;
    }

    struct free_block *b = p->first;

    p->first = b->next;
    return b;
}

static void pool_destroy(struct pool *p)
{
    while (p->chunks != NULL) {
        struct chunk *next = p->chunks->next;

        free(p->chunks);
        p->chunks = next;
    }
    p->first = NULL;
}

static int chunk_count(const struct pool *p)
{
    int count = 0;

    for (const struct chunk *c = p->chunks; c != NULL; c = c->next) {
        count++;
    }
    return count;
}

struct item {
    double value;
    int number;
    int spare;
    void *extra;
};

int main(void)
{
    enum { ITEMS = 250 };
    struct pool pool;
    struct item *items[ITEMS];

    if (!pool_init(&pool, sizeof(struct item))) {
        return 1;
    }
    for (int round = 0; round < 2; round++) {
        for (int i = 0; i < ITEMS; i++) {
            items[i] = pool_get(&pool);
            if (items[i] == NULL) {
                pool_destroy(&pool);
                return 1;
            }
            *items[i] = (struct item){.number = i};
        }
        for (int i = 0; i < ITEMS; i++) {
            assert(items[i]->number == i);
        }
        printf("%s%d chunks\n", round == 0 ? "" : "still ", chunk_count(&pool));
        for (int i = 0; i < ITEMS; i++) {
            pool_put(&pool, items[i]);
        }
    }
    pool_destroy(&pool);
    return 0;
}
