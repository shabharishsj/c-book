#include <limits.h>
#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, EACH = 50000 };

static atomic_int largest = INT_MIN;

static void keep_largest(atomic_int *record, int value)
{
    int seen = atomic_load(record);

    while (value > seen
           && !atomic_compare_exchange_weak(record, &seen, value)) {
        /* seen is up to date now: check again */
    }
}

static int measure(void *argument)
{
    const int *number = argument;

    for (int i = 0; i < EACH; i++) {
        keep_largest(&largest, (int)((i * 7919LL + *number) % 100003) - 60000);
    }
    return 0;
}

int main(void)
{
    thrd_t threads[THREADS];
    int numbers[THREADS] = {0, 1, 2, 3};

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], measure, &numbers[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        thrd_join(threads[i], NULL);
    }
    printf("%d\n", atomic_load(&largest));
    return 0;
}
