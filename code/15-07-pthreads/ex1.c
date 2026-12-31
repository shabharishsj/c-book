#include <pthread.h>
#include <stdint.h>
#include <stdio.h>

static void *twice(void *argument)
{
    intptr_t number = (intptr_t)argument;

    return (void *)(number * 2);
}

int main(void)
{
    pthread_t a;
    pthread_t b;
    void *result = NULL;

    if (pthread_create(&a, NULL, twice, (void *)(intptr_t)21) != 0
        || pthread_create(&b, NULL, twice, (void *)(intptr_t)5) != 0) {
        return 1;
    }
    pthread_join(b, &result);
    printf("%d\n", (int)(intptr_t)result);
    pthread_join(a, &result);
    printf("%d\n", (int)(intptr_t)result);
    printf("%d\n", pthread_create(&a, NULL, twice, NULL));
    pthread_join(a, NULL);
    return 0;
}
