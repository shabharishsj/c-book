#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { WORKERS = 4, PLACES = 8, MOST = 1000, LARGEST = 1000000 };

struct task {
    long number;
    int steps;                          /* out */
};

struct queue {
    pthread_mutex_t lock;               /* protects everything below */
    pthread_cond_t changed;
    struct task *items[PLACES];
    unsigned int in;
    unsigned int out;
    bool closed;
};

static void put(struct queue *q, struct task *t)
{
    pthread_mutex_lock(&q->lock);
    while (q->in - q->out == PLACES) {
        pthread_cond_wait(&q->changed, &q->lock);
    }
    q->items[q->in % PLACES] = t;
    q->in++;
    pthread_cond_broadcast(&q->changed);
    pthread_mutex_unlock(&q->lock);
}

/* NULL: the queue is closed and empty. */
static struct task *take(struct queue *q)
{
    struct task *t = NULL;

    pthread_mutex_lock(&q->lock);
    while (q->in == q->out && !q->closed) {
        pthread_cond_wait(&q->changed, &q->lock);
    }
    if (q->in != q->out) {
        t = q->items[q->out % PLACES];
        q->out++;
        pthread_cond_broadcast(&q->changed);
    }
    pthread_mutex_unlock(&q->lock);
    return t;
}

static void close_queue(struct queue *q)
{
    pthread_mutex_lock(&q->lock);
    q->closed = true;
    pthread_cond_broadcast(&q->changed);
    pthread_mutex_unlock(&q->lock);
}

static int count_steps(long long n)
{
    int steps = 0;

    while (n != 1) {
        n = n % 2 == 0 ? n / 2 : 3 * n + 1;
        steps++;
    }
    return steps;
}

static void *worker(void *argument)
{
    struct queue *q = argument;

    for (struct task *t = take(q); t != NULL; t = take(q)) {
        t->steps = count_steps(t->number);      /* without the lock */
    }
    return NULL;
}

int main(void)
{
    static struct task tasks[MOST];
    static struct queue q = {
        .lock = PTHREAD_MUTEX_INITIALIZER, .changed = PTHREAD_COND_INITIALIZER
    };
    pthread_t workers[WORKERS];
    int count = 0;
    long number = 0;

    for (int i = 0; i < WORKERS; i++) {
        int error = pthread_create(&workers[i], NULL, worker, &q);

        if (error != 0) {
            fprintf(stderr, "ex5: %s\n", strerror(error));
            return 1;
        }
    }
    while (count < MOST && scanf("%ld", &number) == 1 && number >= 1 && number <= LARGEST) {
        tasks[count].number = number;
        put(&q, &tasks[count]);
        count++;
    }
    close_queue(&q);
    for (int i = 0; i < WORKERS; i++) {
        pthread_join(workers[i], NULL);
    }
    for (int i = 0; i < count; i++) {
        printf("%ld: %d steps\n", tasks[i].number, tasks[i].steps);
    }
    return 0;
}
