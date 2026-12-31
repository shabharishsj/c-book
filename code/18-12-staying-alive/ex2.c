#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct life {
    const char *name;
    uint32_t limit;                             /* ms */
    uint32_t last;                              /* reported at this time */
};

static bool all_alive(const struct life *jobs, int count, uint32_t now)
{
    for (int i = 0; i < count; i++) {
        if (now - jobs[i].last > jobs[i].limit) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    struct life jobs[] = {{"control", 50, 0u - 20}, {"radio", 10000, 0u - 9000}};

    printf("%d", all_alive(jobs, 2, 0u - 10));
    printf("%d", all_alive(jobs, 2, 30));
    printf("%d", all_alive(jobs, 2, 31));
    jobs[0].last = 900;
    printf("%d", all_alive(jobs, 2, 940));
    jobs[0].last = 1000;
    printf("%d\n", all_alive(jobs, 2, 1001));
    return 0;
}
