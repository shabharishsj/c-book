#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct job {
    const char *name;
    uint32_t period;
    uint32_t last;
};

/* So many ms until the first job is due. */
static uint32_t until_next(const struct job *jobs, size_t count, uint32_t now)
{
    uint32_t least = UINT32_MAX;

    for (size_t i = 0; i < count; i++) {
        uint32_t since = now - jobs[i].last;
        uint32_t left = since >= jobs[i].period ? 0 : jobs[i].period - since;

        least = left < least ? left : least;
    }
    return least;
}

int main(void)
{
    struct job jobs[] = {{"measure", 1000, 0}, {"send", 2500, 0}};
    uint32_t now = 0;
    int woken = 0;

    while (now < 5000) {
        now += until_next(jobs, 2, now);        /* sleep, and correct the clock */
        woken++;
        printf("%u:", (unsigned)now);
        for (size_t i = 0; i < 2; i++) {
            if (now - jobs[i].last >= jobs[i].period) {
                jobs[i].last += jobs[i].period;
                printf(" %s", jobs[i].name);
            }
        }
        printf("\n");
    }
    printf("woken %d times instead of 5000\n", woken);
    return 0;
}
