#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

#define LONGEST_PAUSE_MS 1000

struct sensor {
    int ready_at;           /* ms */
};

static int now;             /* ms, only played */

static void wait_ms(int ms)
{
    now += ms;
}

static bool retry(bool (*action)(void *data), void *data, int tries, int pause_ms)
{
    for (int i = 1; i <= tries; i++) {
        if (action(data)) {
            return true;
        }
        if (i < tries) {
            if (pause_ms > LONGEST_PAUSE_MS) {
                pause_ms = LONGEST_PAUSE_MS;
            }
            wait_ms(pause_ms);
            pause_ms *= 2;
        }
    }
    return false;
}

static bool sensor_ask(void *data)
{
    const struct sensor *s = data;
    bool ok = now >= s->ready_at;

    printf("  %d ms: %s\n", now, ok ? "answer" : "no answer");
    return ok;
}

int main(void)
{
    struct sensor a = {500};
    struct sensor b = {INT_MAX};

    now = 0;
    printf("sensor A\n");
    printf("%s\n", retry(sensor_ask, &a, 5, 100) ? "success" : "gave up");
    now = 0;
    printf("sensor B\n");
    printf("%s\n", retry(sensor_ask, &b, 6, 300) ? "success" : "gave up");
    return 0;
}
