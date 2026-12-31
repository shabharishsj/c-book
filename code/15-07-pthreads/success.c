#include <pthread.h>
#include <stdio.h>

static void *work(void *argument)
{
    return argument;
}

int main(void)
{
    pthread_attr_t wishes;
    pthread_t helper;

    pthread_attr_init(&wishes);
    if (pthread_attr_setstacksize(&wishes, 1000) != 0) {
        perror("cannot set the size of the stack");
        return 1;
    }
    if (pthread_create(&helper, &wishes, work, NULL) != 0) {
        perror("cannot start a thread");
        return 1;
    }
    pthread_attr_destroy(&wishes);
    pthread_join(helper, NULL);
    return 0;
}
