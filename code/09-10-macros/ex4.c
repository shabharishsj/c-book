#include <stdio.h>

enum { SENSORS = 3 };

static const double scale = 0.5;

static inline double to_volts(int raw)
{
    return raw * scale;
}

static inline double larger(double a, double b)
{
    return a > b ? a : b;
}

int main(void)
{
    const int raw[SENSORS] = {4, 10, 6};
    double highest = 0.0;

    for (int i = 0; i < SENSORS; i++) {
        highest = larger(highest, to_volts(raw[i]));
    }
    printf("%.1f V\n", highest);
    return 0;
}
