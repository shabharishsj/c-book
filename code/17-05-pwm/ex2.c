#include <stdio.h>

enum { SHORTEST = 1000, RANGE = 1000, MOST = 180 };

/* The compare value for this angle. */
static int servo_compare(int degrees)
{
    if (degrees < 0) {
        degrees = 0;
    } else if (degrees > MOST) {
        degrees = MOST;
    }
    return SHORTEST + (degrees * RANGE + MOST / 2) / MOST;
}

int main(void)
{
    const int angles[] = {0, 45, 90, 180, 1, 200, -30};

    for (int i = 0; i < 7; i++) {
        printf("%d: %d\n", angles[i], servo_compare(angles[i]));
    }
    return 0;
}
