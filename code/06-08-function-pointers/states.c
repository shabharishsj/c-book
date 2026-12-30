#include <stdio.h>

typedef enum { GREEN, YELLOW, RED, STATES } State;
typedef State (*StateFunction)(int seconds);

State green(int seconds)
{
    printf("green %d s\n", seconds);
    return YELLOW;
}

State yellow(int seconds)
{
    printf("yellow %d s\n", seconds / 10);
    return RED;
}

State red(int seconds)
{
    printf("red %d s\n", seconds * 2);
    return GREEN;
}

int main(void)
{
    static const StateFunction table[STATES] = {
        [GREEN] = green, [YELLOW] = yellow, [RED] = red
    };
    State now = GREEN;

    for (int i = 0; i < 4; i++) {
        now = table[now](30);
    }
    return 0;
}
