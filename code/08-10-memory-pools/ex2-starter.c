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

static void pool_init(struct pool *p)
{
    /* your code here */
}

static struct point *pool_get(struct pool *p)
{
    /* your code here */
}

static void pool_put(struct pool *p, struct point *point)
{
    /* your code here */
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
