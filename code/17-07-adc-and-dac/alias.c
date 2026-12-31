#include <math.h>
#include <stdio.h>

static const double TURN = 6.283185307179586;   /* 2 pi */

int main(void)
{
    /* A vibration of 9 Hz, measured 10 times per second. */
    for (int i = 0; i <= 10; i++) {
        double t = i / 10.0;
        int fast = (int)lround(10 * sin(TURN * 9 * t));
        int slow = (int)lround(-10 * sin(TURN * 1 * t));     /* upside down */

        printf("%.1f s: 9 Hz gives %3d, 1 Hz gives %3d\n", t, fast, slow);
    }
    return 0;
}
