#include <stdio.h>
#include <threads.h>

enum { THREADS = 3 };

static int square(void *argument)
{
    const int *number = argument;

    return *number * *number;
}

int main(void)
{
    int numbers[THREADS] = {10, 20, 30};
    thrd_t threads[THREADS];

    for (int i = 0; i < THREADS; i++) {
        if (thrd_create(&threads[i], square, &numbers[i]) != thrd_success) {
            fprintf(stderr, "cannot start a thread\n");
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        printf("%d\n", result);
    }
    return 0;
}
