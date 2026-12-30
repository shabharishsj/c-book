#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { PLACES = 100, THREADS = 4, ROUNDS = 20000 };

_Static_assert(sizeof(unsigned long) == 8, "top needs 64 bits");

static atomic_ulong top = 0;            /* counter above, place + 1 below */
static atomic_int below[PLACES];        /* place + 1 of the one below, or 0 */

static int place_of(unsigned long word)
{
    return (int)(word & 0xFFFFFFFFUL) - 1;
}

/* A new word for top, with the counter one larger than in old. */
static unsigned long next_word(unsigned long old, int place)
{
    return ((old >> 32) + 1) << 32 | (unsigned long)(place + 1);
}

static void push(int place)
{
    unsigned long seen = atomic_load(&top);

    do {
        atomic_store(&below[place], place_of(seen) + 1);
    } while (!atomic_compare_exchange_weak(&top, &seen, next_word(seen, place)));
}

/* -1 if the pile is empty. */
static int pop(void)
{
    unsigned long seen = atomic_load(&top);

    while (place_of(seen) >= 0) {
        int place = place_of(seen);
        int under = atomic_load(&below[place]) - 1;

        if (atomic_compare_exchange_weak(&top, &seen, next_word(seen, under))) {
            return place;
        }
    }
    return -1;
}

static int worker(void *argument)
{
    (void)argument;
    for (int i = 0; i < ROUNDS; i++) {
        int place = pop();

        if (place >= 0) {
            push(place);
        }
    }
    return 0;
}

int main(void)
{
    thrd_t threads[THREADS];
    bool seen[PLACES] = {false};
    bool good = true;
    int count = 0;

    for (int i = 0; i < PLACES; i++) {
        push(i);
    }
    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], worker, NULL) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(threads[i], NULL);
    }
    for (int place = pop(); place >= 0 && good; place = pop()) {
        good = !seen[place];
        seen[place] = true;
        count++;
    }
    if (good && count == PLACES) {
        printf("%d places, all different\n", count);
    } else {
        printf("the pile is damaged\n");
    }
    return 0;
}
