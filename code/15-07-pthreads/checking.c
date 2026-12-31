#include <pthread.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    pthread_mutexattr_t wishes;
    pthread_mutex_t lock;

    pthread_mutexattr_init(&wishes);
    pthread_mutexattr_settype(&wishes, PTHREAD_MUTEX_ERRORCHECK);
    pthread_mutex_init(&lock, &wishes);
    pthread_mutexattr_destroy(&wishes);

    printf("lock:   %s\n", strerror(pthread_mutex_lock(&lock)));
    printf("again:  %s\n", strerror(pthread_mutex_lock(&lock)));
    printf("unlock: %s\n", strerror(pthread_mutex_unlock(&lock)));
    printf("again:  %s\n", strerror(pthread_mutex_unlock(&lock)));
    pthread_mutex_destroy(&lock);
    return 0;
}
