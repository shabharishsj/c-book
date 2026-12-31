#include <stdio.h>

enum state { LOCKED, UNLOCKED, STATES };
enum event { COIN, PUSH, EVENTS };

static const enum state next[STATES][EVENTS] = {
    [LOCKED] = {[COIN] = UNLOCKED, [PUSH] = LOCKED},
    [UNLOCKED] = {[COIN] = UNLOCKED, [PUSH] = LOCKED}
};

int main(void)
{
    enum state state = LOCKED;
    int through = 0;

    for (const char *p = "PCPPCCPP"; *p != '\0'; p++) {
        enum event e = *p == 'C' ? COIN : PUSH;

        through += state == UNLOCKED && e == PUSH;
        state = next[state][e];
        putchar(state == LOCKED ? 'L' : 'U');
    }
    printf(" %d\n", through);
    return 0;
}
