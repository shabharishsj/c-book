#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { OFFICES = 4 };

static atomic_int seats = 1000;

static bool sell(void)
{
    if (seats > 0) {
        thrd_yield();
        seats = seats - 1;
        return true;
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
    printf("%d sold, %d left\n", total, seats);
    return 0;
}
