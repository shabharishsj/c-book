#include <stdio.h>

enum event { RESET, TIMER, SERIAL, BUTTON, EVENTS };

typedef void (*handler)(void);

static void on_reset(void)
{
    printf("reset\n");
}

static void on_timer(void)
{
    printf("timer\n");
}

static void on_button(void)
{
    printf("button\n");
}

static const handler vectors[EVENTS] = {
    [RESET] = on_reset, [TIMER] = on_timer, [BUTTON] = on_button
};

static void core(enum event e)
{
    if (vectors[e] == NULL) {
        printf("unexpected %d\n", (int)e);
        return;
    }
    vectors[e]();
}

int main(void)
{
    for (int e = 0; e < EVENTS; e++) {
        core((enum event)e);
        fflush(stdout);
    }
    return 0;
}
