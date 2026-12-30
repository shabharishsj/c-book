#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { LIVE = 1000, ROUNDS = 10000000 };

union slot {
    union slot *next;
    unsigned char bytes[64];
};

static union slot slots[LIVE];
static union slot *first;

static void *pool_get(void)
{
    union slot *s = first;

    first = s->next;
    return s;
}

static void pool_put(void *block)
{
    union slot *s = block;

    s->next = first;
    first = s;
}

static double seconds_since(clock_t start)
{
    return (double)(clock() - start) / CLOCKS_PER_SEC;
}

int main(void)
{
    static unsigned char *live[LIVE];
    clock_t start = clock();

    for (int i = 0; i < ROUNDS; i++) {
        int k = i * 7 % LIVE;

        free(live[k]);
        live[k] = malloc(64);
        if (live[k] == NULL) {
            return 1;
        }
        live[k][0] = 1;
    }
    printf("malloc: %.3f s\n", seconds_since(start));
    for (int k = 0; k < LIVE; k++) {
        free(live[k]);
    }

    for (int i = 0; i < LIVE; i++) {
        pool_put(&slots[i]);
    }
    for (int k = 0; k < LIVE; k++) {
        live[k] = pool_get();
    }
    start = clock();
    for (int i = 0; i < ROUNDS; i++) {
        int k = i * 7 % LIVE;

        pool_put(live[k]);
        live[k] = pool_get();
        live[k][0] = 1;
    }
    printf("pool:   %.3f s\n", seconds_since(start));
    return 0;
}
