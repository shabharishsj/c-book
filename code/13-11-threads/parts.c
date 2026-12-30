#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, NUMBERS = 1000 };

struct part {
    const int *numbers;         /* only read */
    int count;
    long sum;                   /* written by exactly one thread */
};

static int add_part(void *argument)
{
    struct part *p = argument;

    for (int i = 0; i < p->count; i++) {
        p->sum += p->numbers[i];
    }
    return 0;
}

int main(void)
{
    static int numbers[NUMBERS];
    struct part parts[THREADS] = {{0}};
    thrd_t threads[THREADS];
    int each = NUMBERS / THREADS;
    long total = 0;

    for (int i = 0; i < NUMBERS; i++) {
        numbers[i] = i + 1;
    }
    for (int t = 0; t < THREADS; t++) {
        parts[t].numbers = numbers + t * each;
        parts[t].count = each;
        if (thrd_create(&threads[t], add_part, &parts[t]) != thrd_success) {
            fprintf(stderr, "cannot start a thread\n");
            return 1;
        }
    }
    for (int t = 0; t < THREADS; t++) {
        thrd_join(threads[t], NULL);
        total += parts[t].sum;
    }
    printf("%ld\n", total);
    return 0;
}
