#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { TOO_MANY = 3, GOOD_AFTER_MS = 60000 };

struct note {                                   /* in .noinit on the chip */
    unsigned int resets;                        /* in a row, without power off */
};

/* At the start. true: only do what is absolutely necessary. */
static bool safe_mode_needed(struct note *n, bool power_was_off)
{
    if (power_was_off) {
        n->resets = 0;                          /* somebody has switched it on anew */
    } else {
        n->resets++;                            /* watchdog, brown-out, crash ... */
    }
    return n->resets >= TOO_MANY;
}

/* From the main loop: if it has run well for a while, forget the past. */
static void running_well(struct note *n, uint32_t ms_since_start)
{
    if (ms_since_start >= GOOD_AFTER_MS) {
        n->resets = 0;
    }
}

int main(void)
{
    struct note n = {0};

    printf("%d ", safe_mode_needed(&n, true));          /* switched on */
    printf("%d ", safe_mode_needed(&n, false));         /* 1st reset in a row */
    printf("%d ", safe_mode_needed(&n, false));         /* 2nd */
    running_well(&n, 5000);                             /* not for long */
    printf("%d ", safe_mode_needed(&n, false));         /* 3rd: enough */
    running_well(&n, 60000);                            /* a whole minute */
    printf("%d\n", safe_mode_needed(&n, false));        /* 1st again */
    return 0;
}
