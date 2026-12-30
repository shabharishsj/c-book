#include <stdio.h>
#include <threads.h>

static int work(void *argument)
{
    const int *number = argument;

    return *number * *number;
}

int main(void)
{
    thrd_t helper;
    int number = 12;
    int result = 0;

    if (thrd_create(&helper, work, &number) != thrd_success) {
        fprintf(stderr, "cannot start a thread\n");
        return 1;
    }
    /* here, main and work are running at the same time */
    thrd_join(helper, &result);
    printf("the helper says %d\n", result);
    return 0;
}
