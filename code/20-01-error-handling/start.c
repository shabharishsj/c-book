#include <stdbool.h>
#include <stdio.h>

static int calls;
static int fail_at;         /* this call fails. 0: none */

static bool take(const char *name)
{
    calls++;
    if (calls == fail_at) {
        printf("  %s: FAILED\n", name);
        return false;
    }
    printf("  + %s\n", name);
    return true;
}

static void give_back(const char *name)
{
    printf("  - %s\n", name);
}

static bool garden_start(void)
{
    if (!take("memory")) {
        return false;                   /* nothing to clean up yet */
    }
    if (!take("log file")) {
        goto free_memory;
    }
    if (!take("pump")) {
        goto close_log;
    }
    return true;                        /* everything is kept */

close_log:
    give_back("log file");
free_memory:
    give_back("memory");
    return false;
}

int main(void)
{
    for (fail_at = 1; fail_at <= 4; fail_at++) {
        calls = 0;
        printf("call %d fails:\n", fail_at);
        printf("  result: %s\n", garden_start() ? "started" : "not started");
    }
    return 0;
}
