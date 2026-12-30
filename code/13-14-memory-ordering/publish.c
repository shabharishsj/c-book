#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

static int message[2];                  /* ordinary variables */
static atomic_int ready = 0;

static int writer(void *argument)
{
    (void)argument;
    message[0] = 20;
    message[1] = 27;
    atomic_store_explicit(&ready, 1, memory_order_release);
    return 0;
}

int main(void)
{
    thrd_t helper;

    if (thrd_create(&helper, writer, NULL) != thrd_success) {
        return 1;
    }
    while (atomic_load_explicit(&ready, memory_order_acquire) == 0) {
        thrd_yield();
    }
    printf("%d%d\n", message[0], message[1]);   /* certainly complete */
    thrd_join(helper, NULL);
    return 0;
}
