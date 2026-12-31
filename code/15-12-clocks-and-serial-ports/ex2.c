#include <stdio.h>
#include <time.h>

static struct timespec difference(struct timespec a, struct timespec b)
{
    struct timespec d = {.tv_sec = b.tv_sec - a.tv_sec, .tv_nsec = b.tv_nsec - a.tv_nsec};

    if (d.tv_nsec < 0) {
        d.tv_nsec += 1000000000;
        d.tv_sec--;
    }
    return d;
}

static void test(struct timespec a, struct timespec b)
{
    struct timespec d = difference(a, b);

    printf("%lld s %ld ns\n", (long long)d.tv_sec, d.tv_nsec);
}

int main(void)
{
    test((struct timespec){10, 100}, (struct timespec){12, 500});
    test((struct timespec){10, 900000000}, (struct timespec){12, 100000000});
    test((struct timespec){5, 7}, (struct timespec){5, 7});
    return 0;
}
