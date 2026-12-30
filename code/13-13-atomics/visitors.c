#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { EACH = 1000000 };

static atomic_int visitors = 0;         /* was: static int */

static int count(void *argument)
{
    (void)argument;
    for (int i = 0; i < EACH; i++) {
        visitors++;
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
