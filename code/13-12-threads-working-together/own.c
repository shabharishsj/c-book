#include <stdio.h>
#include <threads.h>

static once_flag prepared = ONCE_FLAG_INIT;
static int factor = 0;
static _Thread_local int calls = 0;     /* one for each thread */

static void prepare(void)
{
    printf("prepared\n");
    factor = 3;
}

static int times_factor(int x)
{
    call_once(&prepared, prepare);
    calls++;
    return x * factor;
}

static int work(void *argument)
{
    const int *rounds = argument;

    for (int i = 0; i < *rounds; i++) {
        times_factor(i);
    }
    return calls;
}

int main(void)
{
    int rounds[2] = {5, 8};
    thrd_t threads[2];

    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], work, &rounds[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < 2; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        printf("thread %d: %d calls\n", i, result);
    }
    printf("main: %d calls\n", calls);
    return 0;
}
