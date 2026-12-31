#include <pthread.h>
#include <stdio.h>
#include <string.h>

enum { THREADS = 4, COUNT = 1000000 };

struct task {
    const int *values;          /* in: the piece of this thread */
    int count;
    long long sum;              /* out */
};

static void *add_up(void *argument)
{
    struct task *t = argument;
    long long sum = 0;

    for (int i = 0; i < t->count; i++) {
        sum += t->values[i];
    }
    t->sum = sum;
    return NULL;
}

int main(void)
{
    static int values[COUNT];
    pthread_t helpers[THREADS];
    struct task tasks[THREADS];
    int started = 0;
    long long total = 0;

    for (int i = 0; i < COUNT; i++) {
        values[i] = i % 10;
    }
    for (int i = 0; i < THREADS; i++) {
        int from = i * (COUNT / THREADS);

        tasks[i] = (struct task){.values = &values[from], .count = COUNT / THREADS};

        int error = pthread_create(&helpers[i], NULL, add_up, &tasks[i]);

        if (error != 0) {
            fprintf(stderr, "cannot start a thread: %s\n", strerror(error));
            break;
        }
        started++;
    }
    for (int i = 0; i < started; i++) {
        pthread_join(helpers[i], NULL);
        total += tasks[i].sum;
    }
    if (started < THREADS) {
        return 1;
    }
    printf("sum %lld\n", total);
    return 0;
}
