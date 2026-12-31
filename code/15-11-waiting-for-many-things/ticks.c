#include <poll.h>
#include <stdio.h>
#include <time.h>

/* Milliseconds from a clock that never jumps. */
static long long now_ms(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

int main(void)
{
    long long start = now_ms();
    long long next = start + 100;               /* the next appointment */

    for (int ticks = 0; ticks < 3; ) {
        long long left = next - now_ms();

        /* a real program has its descriptors here in place of NULL, 0 */
        if (left > 0 && poll(NULL, 0, (int)left) != 0) {
            continue;       /* a descriptor was the reason, or a signal */
        }
        ticks++;
        printf("tick %d after about %lld ms\n", ticks, (now_ms() - start) / 100 * 100);
        next += 100;                            /* not: now + 100 */
    }
    return 0;
}
