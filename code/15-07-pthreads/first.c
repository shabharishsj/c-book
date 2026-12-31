#include <pthread.h>
#include <stdio.h>
#include <string.h>

static void *work(void *argument)
{
    int *number = argument;

    *number = *number * *number;
    return NULL;
}

int main(void)
{
    pthread_t helper;
    int number = 12;
    int error = pthread_create(&helper, NULL, work, &number);

    if (error != 0) {
        fprintf(stderr, "cannot start a thread: %s\n", strerror(error));
        return 1;
    }
    pthread_join(helper, NULL);
    printf("the helper says %d\n", number);
    return 0;
}
