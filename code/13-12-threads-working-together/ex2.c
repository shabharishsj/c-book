#include <stdio.h>
#include <threads.h>

enum { SIZE = 4, LAST = 1000 };

struct queue {
    mtx_t lock;                 /* protects everything in here */
    cnd_t changed;
    int items[SIZE];
    int count;                  /* how many are in it */
    int first;                  /* the place of the oldest one */
};

static struct queue queue;

static void queue_put(struct queue *q, int item)
{
    mtx_lock(&q->lock);
    while (q->count == SIZE) {
        cnd_wait(&q->changed, &q->lock);
    }
    q->items[(q->first + q->count) % SIZE] = item;
    q->count++;
    cnd_broadcast(&q->changed);
    mtx_unlock(&q->lock);
}

static int queue_take(struct queue *q)
{
    mtx_lock(&q->lock);
    while (q->count == 0) {
        cnd_wait(&q->changed, &q->lock);
    }

    int item = q->items[q->first];

    q->first = (q->first + 1) % SIZE;
    q->count--;
    cnd_broadcast(&q->changed);
    mtx_unlock(&q->lock);
    return item;
}

static int consumer(void *argument)
{
    int *sum = argument;

    for (int n = queue_take(&queue); n != 0; n = queue_take(&queue)) {
        *sum += n;
    }
    return 0;
}

int main(void)
{
    int sums[2] = {0};
    thrd_t threads[2];

    if (mtx_init(&queue.lock, mtx_plain) != thrd_success
        || cnd_init(&queue.changed) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], consumer, &sums[i]) != thrd_success) {
            return 1;
        }
    }
    for (int n = 1; n <= LAST; n++) {
        queue_put(&queue, n);
    }
    queue_put(&queue, 0);               /* one end sign for each consumer */
    queue_put(&queue, 0);
    for (int i = 0; i < 2; i++) {
        thrd_join(threads[i], NULL);
    }
    printf("%d\n", sums[0] + sums[1]);
    cnd_destroy(&queue.changed);
    mtx_destroy(&queue.lock);
    return 0;
}
