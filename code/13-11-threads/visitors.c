#include <stdio.h>
#include <threads.h>

enum { EACH = 1000000 };

static int visitors = 0;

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

    thrd_create(&a, count, NULL);
    thrd_create(&b, count, NULL);
    thrd_join(a, NULL);
    thrd_join(b, NULL);
    printf("%d\n", visitors);
    return 0;
}
