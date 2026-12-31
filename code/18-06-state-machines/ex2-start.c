#include <stdio.h>

enum state { RED, WAITING, GREEN, BLINKING, STATES };
enum event { BUTTON, TIME, EVENTS };

static const enum state next[STATES][EVENTS] = {
    [RED] = {[BUTTON] = RED, [TIME] = RED}      /* TODO */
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
