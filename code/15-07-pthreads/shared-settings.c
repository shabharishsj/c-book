#include <pthread.h>
#include <stdio.h>

enum { READERS = 3, TURNS = 1000 };

/* Both numbers always belong together: high is low + 10. */
static struct { int low; int high; } limits = {0, 10};
static pthread_rwlock_t lock = PTHREAD_RWLOCK_INITIALIZER;

static void *reader(void *argument)
{
    int *wrong = argument;

    for (int i = 0; i < TURNS; i++) {
        pthread_rwlock_rdlock(&lock);           /* together with other readers */
        if (limits.high - limits.low != 10) {
            (*wrong)++;
        }
        pthread_rwlock_unlock(&lock);
    }
    return NULL;
}

int main(void)
{
    pthread_t readers[READERS];
    int wrong[READERS] = {0};
    int total = 0;

    for (int i = 0; i < READERS; i++) {
        if (pthread_create(&readers[i], NULL, reader, &wrong[i]) != 0) {
            return 1;
        }
    }
    for (int i = 0; i < TURNS; i++) {
        pthread_rwlock_wrlock(&lock);           /* alone */
        limits.low++;
        limits.high++;
        pthread_rwlock_unlock(&lock);
    }
    for (int i = 0; i < READERS; i++) {
        pthread_join(readers[i], NULL);
        total += wrong[i];
    }
    printf("limits %d to %d, %d times wrong\n", limits.low, limits.high, total);
    return 0;
}
