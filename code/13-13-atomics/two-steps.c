#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

static atomic_int total = 0;

static int add(void *argument)
{
    (void)argument;
    for (int i = 0; i < 1000000; i++) {
        total = total + 1;              /* one load, and then one store */
    }
    return 0;
}

int main(void)
{
    thrd_t a;
    thrd_t b;

    thrd_create(&a, add, NULL);
    thrd_create(&b, add, NULL);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("%d\n", total);
    return 0;
}
