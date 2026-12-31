#include <stdio.h>

enum state { READY, RUNNING, BLOCKED, SUSPENDED };
enum event { CHOSEN, DISPLACED, DELAY, TIME_OVER, SUSPEND, RESUME };

static enum state next_state(enum state state, enum event event)
{
    switch (event) {
    case CHOSEN:
        return state == READY ? RUNNING : state;
    case DISPLACED:
        return state == RUNNING ? READY : state;
    case DELAY:
        return state == RUNNING ? BLOCKED : state;
    case TIME_OVER:
        return state == BLOCKED ? READY : state;
    case SUSPEND:
        return SUSPENDED;
    case RESUME:
        return state == SUSPENDED ? READY : state;
    }
    return state;
}

int main(void)
{
    static const char *const names[] = {"ready", "running", "blocked", "suspended"};
    const enum event events[] = {CHOSEN, DISPLACED, CHOSEN, DELAY, CHOSEN, TIME_OVER,
                                 SUSPEND, TIME_OVER, RESUME, CHOSEN};
    enum state state = READY;

    for (int i = 0; i < 10; i++) {
        state = next_state(state, events[i]);
        printf("%s\n", names[state]);
    }
    return 0;
}
