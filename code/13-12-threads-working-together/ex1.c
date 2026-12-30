#include <stdio.h>
#include <threads.h>

static _Thread_local int own = 1;
static mtx_t lock;
static int all = 0;             /* only while holding lock */

static int work(void *argument)
{
    const int *amount = argument;

    own += *amount;
    own += *amount;
    mtx_lock(&lock);
    all += own;
    mtx_unlock(&lock);
    return own;
}

int main(void)
{
    int amounts[2] = {10, 100};
    thrd_t threads[2];

    own = 5;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        if (thrd_create(&threads[i], work, &amounts[i]) != thrd_success) {
            return 1;
        }
    }
    for (int i = 0; i < 2; i++) {
        int result = 0;

        thrd_join(threads[i], &result);
        printf("%d\n", result);
    }
    printf("%d\n", own);
    printf("%d\n", all);
    mtx_destroy(&lock);
    return 0;
}
