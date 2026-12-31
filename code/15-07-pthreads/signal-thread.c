#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static bool stop = false;

static void *signal_thread(void *argument)
{
    const sigset_t *wanted = argument;
    int number = 0;

    sigwait(wanted, &number);
    printf("signal thread: SIGTERM\n");
    pthread_mutex_lock(&lock);                  /* everything is allowed here */
    stop = true;
    pthread_cond_broadcast(&changed);
    pthread_mutex_unlock(&lock);
    return NULL;
}

int main(void)
{
    static sigset_t wanted;
    pthread_t helper;

    sigemptyset(&wanted);
    sigaddset(&wanted, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &wanted, NULL);  /* before the first thread */
    if (pthread_create(&helper, NULL, signal_thread, &wanted) != 0) {
        return 1;
    }
    kill(getpid(), SIGTERM);

    pthread_mutex_lock(&lock);
    while (!stop) {
        pthread_cond_wait(&changed, &lock);
    }
    pthread_mutex_unlock(&lock);
    pthread_join(helper, NULL);
    printf("main: finished\n");
    return 0;
}
