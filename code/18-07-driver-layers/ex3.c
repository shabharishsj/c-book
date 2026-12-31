#include <stdbool.h>
#include <stdio.h>

/* The border: temperature in tenths of a degree. */
struct sensor {
    bool (*read)(int *tenths);
};

static bool old_read(int *tenths)
{
    int raw = 215;                              /* counts in tenths by itself */

    *tenths = raw;
    return true;
}

static bool new_read(int *tenths)
{
    int raw = 172;                              /* counts in eighths of a degree */

    *tenths = raw * 10 / 8;
    return true;
}

int main(void)
{
    static const struct sensor sensors[] = {{old_read}, {new_read}};

    for (int i = 0; i < 2; i++) {
        int t = 0;

        if (sensors[i].read(&t)) {
            printf("%d.%d %s\n", t / 10, t % 10, t < 200 ? "too cold" : "warm enough");
        }
    }
    return 0;
}
