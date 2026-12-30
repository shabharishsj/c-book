#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { OFFICES = 4 };

static atomic_int seats = 1000;

static bool sell(void)
{
    int seen = atomic_load(&seats);

    while (seen > 0) {
        if (atomic_compare_exchange_weak(&seats, &seen, seen - 1)) {
            return true;
        }
    }
    return false;
}

static int office(void *argument)
{
    int *sold = argument;

    while (sell()) {
        (*sold)++;
    }
    return 0;
}

int main(void)
{
    thrd_t threads[OFFICES];
    int sold[OFFICES] = {0};
    int total = 0;

    for (int i = 0; i < OFFICES; i++) {
        thrd_create(&threads[i], office, &sold[i]);
    }
    for (int i = 0; i < OFFICES; i++) {
        thrd_join(threads[i], NULL);
        total += sold[i];
    }
    printf("%d sold, %d left\n", total, atomic_load(&seats));
    return 0;
}
