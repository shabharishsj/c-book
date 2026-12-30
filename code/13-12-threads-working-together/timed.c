#include <stdio.h>
#include <threads.h>
#include <time.h>

int main(void)
{
    mtx_t lock;
    cnd_t never;
    struct timespec until;
    int result = thrd_success;

    if (mtx_init(&lock, mtx_plain) != thrd_success || cnd_init(&never) != thrd_success) {
        return 1;
    }
    timespec_get(&until, TIME_UTC);
    until.tv_sec += 1;

    mtx_lock(&lock);
    while (result == thrd_success) {            /* nobody ever calls */
        result = cnd_timedwait(&never, &lock, &until);
    }
    mtx_unlock(&lock);
    printf("%s\n", result == thrd_timedout ? "nobody came" : "error");
    cnd_destroy(&never);
    mtx_destroy(&lock);
    return 0;
}
