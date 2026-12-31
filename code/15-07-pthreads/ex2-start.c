#include <pthread.h>
#include <stdio.h>

enum { THREADS = 3, PART = 4 };

struct task {
    const int *values;
    int largest;
};

/* TODO: the function for the threads */

int main(void)
{
    const int values[THREADS * PART] = {4, 9, 2, 7, 15, 3, 8, 1, 6, 12, 11, 5};
    struct task tasks[THREADS];
    int largest = 0;

    /* TODO: start three threads, wait for them, and compare */
    (void)values;
    (void)tasks;
    printf("largest: %d\n", largest);
    return 0;
}
