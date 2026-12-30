#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, EACH = 1000 };

static int next_ticket(void)
{
    static atomic_int last = 0;

    return atomic_fetch_add(&last, 1) + 1;
}

static int customer(void *argument)
{
    long *sum = argument;

    for (int i = 0; i < EACH; i++) {
        *sum += next_ticket();
    }
    return 0;
}

int main(void)
{
    thrd_t threads[THREADS];
    long sums[THREADS] = {0};
    long total = 0;

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], customer, &sums[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(threads[i], NULL);
        total += sums[i];
    }
    printf("%ld\n", total);
    return 0;
}
