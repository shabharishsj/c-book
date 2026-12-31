#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

static void *work(void *argument)
{
    int *result = malloc(sizeof *result);

    (void)argument;
    if (result != NULL) {
        *result = 42;
    }
    return result;
}

int main(void)
{
    pthread_t helper;
    void *place = NULL;

    if (pthread_create(&helper, NULL, work, NULL) != 0) {
        return 1;
    }
    pthread_join(helper, &place);

    int *result = place;

    if (result != NULL) {
        printf("%d\n", *result);
    }
    free(result);
    return 0;
}
