#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

#ifndef ORDER
#define ORDER memory_order_relaxed
#endif

enum { ROUNDS = 200000 };

static atomic_int x;
static atomic_int y;
static atomic_int round_number;         /* both wait for the start of a round */
static atomic_int finished;
static int a;
static int b;

static int thread_1(void *argument)
{
    (void)argument;
    for (int i = 1; i <= ROUNDS; i++) {
        while (atomic_load(&round_number) != i) {
        }
        atomic_store_explicit(&x, 1, ORDER);
        a = atomic_load_explicit(&y, ORDER);
        atomic_fetch_add(&finished, 1);
    }
    return 0;
}

static int thread_2(void *argument)
{
    (void)argument;
    for (int i = 1; i <= ROUNDS; i++) {
        while (atomic_load(&round_number) != i) {
        }
        atomic_store_explicit(&y, 1, ORDER);
        b = atomic_load_explicit(&x, ORDER);
        atomic_fetch_add(&finished, 1);
    }
    return 0;
}

int main(void)
{
    thrd_t t1;
    thrd_t t2;
    int both_zero = 0;

    thrd_create(&t1, thread_1, NULL);
    thrd_create(&t2, thread_2, NULL);
    for (int i = 1; i <= ROUNDS; i++) {
        atomic_store(&x, 0);
        atomic_store(&y, 0);
        atomic_store(&finished, 0);
        atomic_store(&round_number, i);         /* go! */
        while (atomic_load(&finished) != 2) {
        }
        if (a == 0 && b == 0) {
            both_zero++;
        }
    }
    thrd_join(t1, NULL);
    thrd_join(t2, NULL);
    printf("both 0: %s\n", both_zero > 0 ? "yes, it happened" : "never");
    return 0;
}
