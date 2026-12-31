#include <stdio.h>

static double speedup(double share, double factor)
{
    double new_time = (1.0 - share) + share / factor;

    return 1.0 / new_time;
}

static double limit(double share)
{
    return 1.0 / (1.0 - share);
}

int main(void)
{
    static const struct {
        double share;
        double factor;
    } cases[] = {{0.82, 2.0}, {0.82, 10.0}, {0.14, 10.0}, {0.5, 2.0}};

    for (int i = 0; i < 4; i++) {
        printf("%2.0f%% of the time, %2.0f times faster: %.2f\n", cases[i].share * 100.0,
               cases[i].factor, speedup(cases[i].share, cases[i].factor));
    }
    printf("at most for 82%%: %.2f\n", limit(0.82));
    return 0;
}
