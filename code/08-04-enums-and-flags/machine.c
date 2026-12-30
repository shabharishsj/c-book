#include <stdio.h>

enum state { STATE_CLOSED, STATE_OPEN, STATE_LOCKED, STATE_COUNT };
enum event { EVENT_PUSH, EVENT_PULL, EVENT_KEY, EVENT_COUNT };

static const enum state next[STATE_COUNT][EVENT_COUNT] = {
    [STATE_CLOSED] = {
        [EVENT_PUSH] = STATE_CLOSED, [EVENT_PULL] = STATE_OPEN, [EVENT_KEY] = STATE_LOCKED
    },
    [STATE_OPEN] = {
        [EVENT_PUSH] = STATE_CLOSED, [EVENT_PULL] = STATE_OPEN, [EVENT_KEY] = STATE_OPEN
    },
    [STATE_LOCKED] = {
        [EVENT_PUSH] = STATE_LOCKED, [EVENT_PULL] = STATE_LOCKED, [EVENT_KEY] = STATE_CLOSED
    }
};

static const char *const state_names[STATE_COUNT] = {
    [STATE_CLOSED] = "closed", [STATE_OPEN] = "open", [STATE_LOCKED] = "locked"
};

int main(void)
{
    const enum event events[] = {
        EVENT_KEY, EVENT_PULL, EVENT_KEY, EVENT_PULL, EVENT_KEY, EVENT_PUSH
    };
    enum state state = STATE_CLOSED;

    printf("%s", state_names[state]);
    for (size_t i = 0; i < sizeof events / sizeof events[0]; i++) {
        state = next[state][events[i]];
        printf(" -> %s", state_names[state]);
    }
    printf("\n");
    return 0;
}
