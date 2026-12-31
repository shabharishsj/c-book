#include <stdbool.h>
#include <stdio.h>

enum state { READY, HEATING, BREWING };

static enum state state = READY;
static int since;

static void enter(enum state next, int now)
{
    static const char *const names[] = {"ready", "heating", "brewing"};

    state = next;
    since = now;
    printf("%s ", names[next]);
}

static void update(int now, bool button)
{
    since = now;
    switch (state) {
    case READY:
        if (button) {
            enter(HEATING, now);
        }
        break;
    case HEATING:
        if (now - since >= 3) {
            enter(BREWING, now);
        }
        break;
    case BREWING:
        if (now - since >= 2) {
            state = READY;
        }
        break;
    }
}

int main(void)
{
    for (int now = 0; now < 20; now++) {
        update(now, now == 5);
    }
    printf("\n");
    return 0;
}
