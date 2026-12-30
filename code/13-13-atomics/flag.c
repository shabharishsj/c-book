#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

static atomic_bool stop = false;
static atomic_long rounds = 0;

static int work(void *argument)
{
    (void)argument;
    while (!stop) {
        rounds++;
    }
    return 0;
}

int main(void)
{
    thrd_t helper;

    if (thrd_create(&helper, work, NULL) != thrd_success) {
        return 1;
    }
    thrd_sleep(&(struct timespec){.tv_nsec = 20000000}, NULL);  /* 20 ms */
    stop = true;
    thrd_join(helper, NULL);
    printf("%s\n", rounds > 0 ? "it has worked" : "it never got a turn");
    return 0;
}
