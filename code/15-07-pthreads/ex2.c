#include <pthread.h>
#include <stdio.h>
#include <string.h>

enum { THREADS = 3, PART = 4 };

struct task {
    const int *values;
    int largest;
};

static void *search(void *argument)
{
    struct task *t = argument;

    t->largest = t->values[0];
    for (int i = 1; i < PART; i++) {
        if (t->values[i] > t->largest) {
            t->largest = t->values[i];
        }
    }
    return NULL;
}

int main(void)
{
    const int values[THREADS * PART] = {4, 9, 2, 7, 15, 3, 8, 1, 6, 12, 11, 5};
    struct task tasks[THREADS];
    pthread_t helpers[THREADS];
    int largest = 0;

    for (int i = 0; i < THREADS; i++) {
        tasks[i].values = &values[i * PART];

        int error = pthread_create(&helpers[i], NULL, search, &tasks[i]);

        if (error != 0) {
            fprintf(stderr, "cannot start a thread: %s\n", strerror(error));
            return 1;
        }
    }
    for (int i = 0; i < THREADS; i++) {
        pthread_join(helpers[i], NULL);
        if (i == 0 || tasks[i].largest > largest) {
            largest = tasks[i].largest;
        }
    }
    printf("largest: %d\n", largest);
    return 0;
}
