#include <stdio.h>
#include <threads.h>

static int number = 5;

static int change(void *argument)
{
    (void)argument;
    number = number * 2;
    return number + 1;
}

int main(void)
{
    thrd_t t;
    int result = 0;

    number = 7;
    if (thrd_create(&t, change, NULL) != thrd_success) {
        return 1;
    }
    thrd_join(t, &result);
    printf("%d %d\n", number, result);
    return 0;
}
