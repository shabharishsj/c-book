#include <stdbool.h>
#include <stdio.h>

enum { QUIET = 4 };

static bool down;
static int count;

/* 1: pressed just now. -1: released just now. 0: nothing. */
static int update(bool raw)
{
    if (raw) {
        count++;
        if (count == QUIET) {
            down = true;
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    const char *wire = "1100000001111111000010000011111";

    for (int ms = 0; wire[ms] != '\0'; ms++) {
        int event = update(wire[ms] == '0');

        if (event != 0) {
            printf("%d: %s\n", ms, event == 1 ? "pressed" : "released");
        }
    }
    printf("at the end: %s\n", down ? "down" : "up");
    return 0;
}
