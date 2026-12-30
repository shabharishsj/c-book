#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

static int balance = 20000;
static mtx_t lock;

static bool withdraw(int amount)
{
    bool enough;

    mtx_lock(&lock);
    enough = balance >= amount;
    mtx_unlock(&lock);
    thrd_yield();
    if (!enough) {
        return false;
    }
    int rest = balance - amount;

    thrd_yield();
    balance = rest;
    return true;
}

static int customer(void *argument)
{
    int *count = argument;

    while (withdraw(1)) {
        (*count)++;
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;
    int count_a = 0;
    int count_b = 0;

    mtx_init(&lock, mtx_plain);
    thrd_create(&a, customer, &count_a);
    thrd_create(&b, customer, &count_b);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    mtx_destroy(&lock);
    printf("%d withdrawals, balance %d\n", count_a + count_b, balance);
    return 0;
}
