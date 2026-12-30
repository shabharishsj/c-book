#include <stdatomic.h>
#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, SIZE = 100 };

static int squares[SIZE];
static atomic_int prepared = 0;

static void prepare(void)
{
    if (atomic_exchange(&prepared, 1) == 0) {   /* only the first one */
        thrd_sleep(&(struct timespec){.tv_nsec = 10000000}, NULL);  /* takes a while */
        for (int i = 0; i < SIZE; i++) {
            squares[i] = i * i;
        }
    }
}

static int work(void *argument)
{
    int wrong = 0;

    (void)argument;
    prepare();
    for (int i = 0; i < SIZE; i++) {
        if (squares[i] != i * i) {
            wrong++;
        }
    }
    return wrong;
}

int main(void)
{
    thrd_t threads[THREADS];
    int wrong = 0;

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], work, NULL) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        wrong += result;
    }
    printf("%d threads, %d wrong\n", THREADS, wrong);
    return 0;
}
