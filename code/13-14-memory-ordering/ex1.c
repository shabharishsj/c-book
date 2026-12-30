#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

static int sum = 0;                     /* handed over through ready */
static atomic_int ready = 0;

static int calculate(void *argument)
{
    (void)argument;
    for (int i = 1; i <= 1000; i++) {
        sum += i;
    }
    atomic_store_explicit(&ready, 1, memory_order_release);
    return 0;
}

int main(void)
{
    thrd_t helper;

    if (thrd_create(&helper, calculate, NULL) != thrd_success) {
        return 1;
    }
    while (atomic_load_explicit(&ready, memory_order_acquire) == 0) {
        thrd_yield();
    }
    printf("%d\n", sum);
    thrd_join(helper, NULL);
    return 0;
}
