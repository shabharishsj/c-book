#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

enum { SIZE = 16, LAST = 100000 };      /* SIZE must be a power of two */

struct queue {
    int items[SIZE];
    atomic_uint written;                /* changed only by the producer */
    atomic_uint taken;                  /* changed only by the consumer */
};

static struct queue queue;

static bool queue_put(struct queue *q, int item)
{
    unsigned int written = atomic_load_explicit(&q->written, memory_order_relaxed);
    unsigned int taken = atomic_load_explicit(&q->taken, memory_order_acquire);

    if (written - taken == SIZE) {
        return false;
    }
    q->items[written % SIZE] = item;
    atomic_store_explicit(&q->written, written + 1, memory_order_release);
    return true;
}

static bool queue_take(struct queue *q, int *item)
{
    unsigned int taken = atomic_load_explicit(&q->taken, memory_order_relaxed);
    unsigned int written = atomic_load_explicit(&q->written, memory_order_acquire);

    if (written == taken) {
        return false;
    }
    *item = q->items[taken % SIZE];
    atomic_store_explicit(&q->taken, taken + 1, memory_order_release);
    return true;
}

static int producer(void *argument)
{
    (void)argument;
    for (int i = 1; i <= LAST; i++) {
        while (!queue_put(&queue, i)) {
            thrd_yield();
        }
    }
    return 0;
}

int main(void)
{
    thrd_t helper;
    long long sum = 0;
    int item = 0;

    if (thrd_create(&helper, producer, NULL) != thrd_success) {
        return 1;
    }
    while (item != LAST) {
        while (!queue_take(&queue, &item)) {
            thrd_yield();
        }
        sum += item;
    }
    thrd_join(helper, NULL);
    printf("%lld\n", sum);
    return 0;
}
