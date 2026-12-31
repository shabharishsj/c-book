#include <stdint.h>
#include <stdio.h>

enum { STEPS = 16 };

#define ANGLE(d) ((int32_t)((d) * 65536.0 + 0.5))               /* Q16.16 */
#define Q28(x) ((int32_t)((x) * 268435456.0 + 0.5))

static const int32_t turns[STEPS] = {
    ANGLE(45), ANGLE(26.56505), ANGLE(14.03624), ANGLE(7.12502),
    ANGLE(3.57633), ANGLE(1.78991), ANGLE(0.89517), ANGLE(0.44761),
    ANGLE(0.22381), ANGLE(0.11191), ANGLE(0.05595), ANGLE(0.02798),
    ANGLE(0.01399), ANGLE(0.00699), ANGLE(0.00350), ANGLE(0.00175)
};

static void sine_cosine(int32_t angle, int32_t *sine, int32_t *cosine)
{
    int32_t x = Q28(0.6072529);
    int32_t y = 0;

    for (int i = 0; i < STEPS; i++) {
        int32_t dx = y / (1 << i);
        int32_t dy = x / (1 << i);

        if (angle >= 0) {
            x -= dx;
            y += dy;
            angle -= turns[i];
        } else {
            x += dx;
            y -= dy;
            angle += turns[i];
        }
    }
    *sine = y;
    *cosine = x;
}

/* Thousandths, rounded. As an integer, there is no "-0". */
static double rounded(int32_t q28)
{
    int32_t half = q28 >= 0 ? 134217 : -134217;

    return (q28 + half) / 268435 / 1000.0;
}

int main(void)
{
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char rest[2] = "";
        int degrees = 0;
        int32_t s = 0;
        int32_t c = 0;

        number++;
        if (sscanf(line, "%d %1s", &degrees, rest) != 1 || degrees < -90 || degrees > 90) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        sine_cosine(degrees * 65536, &s, &c);
        printf("%d: sin %.3f cos %.3f\n", degrees, rounded(s), rounded(c));
    }
    return 0;
}
