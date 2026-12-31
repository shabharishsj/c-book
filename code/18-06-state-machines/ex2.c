#include <stdio.h>

enum state { RED, WAITING, GREEN, BLINKING, STATES };
enum event { BUTTON, TIME, EVENTS };

static const enum state next[STATES][EVENTS] = {
    [RED] = {[BUTTON] = WAITING, [TIME] = RED},
    [WAITING] = {[BUTTON] = WAITING, [TIME] = GREEN},
    [GREEN] = {[BUTTON] = GREEN, [TIME] = BLINKING},
    [BLINKING] = {[BUTTON] = WAITING, [TIME] = RED}
};

int main(void)
{
    static const char letters[] = "rwgb";
    enum state state = RED;

    for (const char *p = "TBBTBTTBTTBT"; *p != '\0'; p++) {
        state = next[state][*p == 'B' ? BUTTON : TIME];
        putchar(letters[state]);
    }
    printf("\n");
    return 0;
}
