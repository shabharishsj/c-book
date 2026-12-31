#include <stdio.h>

enum valve { CLOSED, OPENING, OPEN, STUCK };

static const char *action(int state)
{
    const char *text = "";

    switch (state) {
    case CLOSED:
        text = "wait";
        break;
    case OPENING:
        text = "count the time";
        break;
    case OPEN:
        text = "watch the pressure";
        break;
    case STUCK:
        text = "report";
        break;
    default:
        text = "close and report";
        break;
    }
    return text;
}

int main(void)
{
    const int states[] = {CLOSED, OPENING, OPEN, STUCK, 99};

    for (int i = 0; i < 5; i++) {
        printf("%d: %s\n", states[i], action(states[i]));
    }
    return 0;
}
