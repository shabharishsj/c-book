#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

static atomic_flag busy = ATOMIC_FLAG_INIT;
static int visitors = 0;                /* only while busy is ours */

static void enter(void)
{
    while (atomic_flag_test_and_set(&busy)) {
        thrd_yield();                   /* somebody else is in there */
    }
}

static void leave(void)
{
    atomic_flag_clear(&busy);
}

static int count(void *argument)
{
    (void)argument;
    for (int i = 0; i < 100000; i++) {
        enter();
        visitors++;
        leave();
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    if (thrd_create(&a, count, NULL) != thrd_success
        || thrd_create(&b, count, NULL) != thrd_success) {
        return 1;
    }
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("%d\n", visitors);
    return 0;
}
