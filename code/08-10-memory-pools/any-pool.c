#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

struct free_block {
    struct free_block *next;
};

struct pool {
    struct free_block *first;
    size_t block_size;
    size_t free_count;
};

/* memory must be aligned for the blocks, and block_size a multiple of the alignment. */
static bool pool_init(struct pool *p, void *memory, size_t block_size, size_t count)
{
    unsigned char *bytes = memory;

    if (block_size < sizeof(struct free_block)
        || block_size % alignof(struct free_block) != 0) {
        return false;
    }
    p->first = NULL;
    p->block_size = block_size;
    p->free_count = count;
    for (size_t i = count; i > 0; i--) {
        struct free_block *b = (struct free_block *)(void *)(bytes + (i - 1) * block_size);

        b->next = p->first;
        p->first = b;
    }
    return true;
}

static void *pool_get(struct pool *p)
{
    struct free_block *b = p->first;

    if (b != NULL) {
        p->first = b->next;
        p->free_count--;
    }
    return b;
}

static void pool_put(struct pool *p, void *block)
{
    struct free_block *b = block;

    if (b != NULL) {
        b->next = p->first;
        p->first = b;
        p->free_count++;
    }
}

struct event {
    double time;
    int kind;
};

int main(void)
{
    static alignas(max_align_t) unsigned char memory[10 * sizeof(struct event)];
    struct pool pool;

    if (!pool_init(&pool, memory, sizeof(struct event), 10)) {
        return 1;
    }

    struct event *e = pool_get(&pool);

    if (e == NULL) {
        return 1;
    }
    *e = (struct event){.time = 1.5, .kind = 3};
    printf("%.1f %d, %zu free\n", e->time, e->kind, pool.free_count);
    pool_put(&pool, e);
    printf("%zu free\n", pool.free_count);
    return 0;
}
