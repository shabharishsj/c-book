#include <assert.h>
#include <stddef.h>
#include <stdio.h>

struct point {
    double x;
    double y;
};

enum { SLOTS = 3 };

union slot {
    union slot *next;
    struct point point;
};

struct pool {
    union slot slots[SLOTS];
    union slot *first;
};

static struct point *pool_get(struct pool *p)
{
    union slot *s = p->first;

    if (s == NULL) {
        return NULL;
    }
    p->first = s->next;
    return &s->point;
}

static void pool_put(struct pool *p, struct point *point)
{
    union slot *s = (union slot *)point;

    s->next = p->first;
    p->first = s;
}

static void pool_init(struct pool *p)
{
    p->first = NULL;
    for (int i = 0; i < SLOTS; i++) {
        pool_put(p, &p->slots[i].point);
    }
}

int main(void)
{
    struct pool pool;
    struct point *p[SLOTS];

    pool_init(&pool);
    for (int i = 0; i < SLOTS; i++) {
        p[i] = pool_get(&pool);
        assert(p[i] != NULL);
        *p[i] = (struct point){i, i * 2};
    }
    assert(pool_get(&pool) == NULL);
    assert(p[0]->y == 0 && p[1]->y == 2 && p[2]->y == 4);
    pool_put(&pool, p[1]);
    assert(pool_get(&pool) == p[1]);
    assert(pool_get(&pool) == NULL);
    printf("All tests passed.\n");
    return 0;
}
