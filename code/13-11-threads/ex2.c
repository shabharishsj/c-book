#include <stdio.h>
#include <threads.h>

enum { THREADS = 4, NUMBERS = 40000 };

struct part {
    const int *numbers;
    int count;
    int largest;
};

static int find_largest(void *argument)
{
    struct part *p = argument;
    int largest = p->numbers[0];

    for (int i = 1; i < p->count; i++) {
        if (p->numbers[i] > largest) {
            largest = p->numbers[i];
        }
    }
    p->largest = largest;
    return 0;
}

int main(void)
{
    static int numbers[NUMBERS];
    struct part parts[THREADS] = {{0}};
    thrd_t threads[THREADS];
    int largest = 0;

    for (int i = 0; i < NUMBERS; i++) {
        numbers[i] = (int)((i * 7919LL) % 100003) - 60000;
    }
    for (int t = 0; t < THREADS; t++) {
        parts[t].numbers = numbers + t * (NUMBERS / THREADS);
        parts[t].count = NUMBERS / THREADS;
        if (thrd_create(&threads[t], find_largest, &parts[t]) != thrd_success) {
            return 1;
        }
    }
    for (int t = 0; t < THREADS; t++) {
        thrd_join(threads[t], NULL);
        printf("part %d: %d\n", t, parts[t].largest);
        if (t == 0 || parts[t].largest > largest) {
            largest = parts[t].largest;
        }
    }
    printf("largest: %d\n", largest);
    return 0;
}
