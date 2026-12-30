#include <stdbool.h>
#include <stdio.h>
#include <threads.h>

static mtx_t lock;              /* protects full and content */
static cnd_t changed;           /* "something has changed in the box" */
static bool full = false;
static int content = 0;

static void put(int value)
{
    mtx_lock(&lock);
    while (full) {
        cnd_wait(&changed, &lock);      /* sleep until there is room */
    }
    content = value;
    full = true;
    cnd_broadcast(&changed);            /* wake everybody who is waiting */
    mtx_unlock(&lock);
}

static int take(void)
{
    mtx_lock(&lock);
    while (!full) {
        cnd_wait(&changed, &lock);      /* sleep until there is something */
    }

    int value = content;

    full = false;
    cnd_broadcast(&changed);
    mtx_unlock(&lock);
    return value;
}

static int producer(void *argument)
{
    (void)argument;
    for (int i = 1; i <= 3; i++) {
        put(i * 10);
    }
    return 0;
}

int main(void)
{
    thrd_t helper;

    if (mtx_init(&lock, mtx_plain) != thrd_success
        || cnd_init(&changed) != thrd_success
        || thrd_create(&helper, producer, NULL) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        printf("%d\n", take());
    }
    thrd_join(helper, NULL);
    cnd_destroy(&changed);
    mtx_destroy(&lock);
    return 0;
}
