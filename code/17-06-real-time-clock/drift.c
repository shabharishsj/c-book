#include <stdio.h>

int main(void)
{
    const int ppm[] = {1, 20, 100, 10000};
    const char *const names[] = {
        "very good, corrected by the chip", "ordinary quartz", "quartz in the cold",
        "oscillator without a quartz"
    };

    for (int i = 0; i < 4; i++) {
        double day = 86400.0 * ppm[i] / 1e6;

        printf("%5d ppm: %7.1f s per day, %8.0f s in 30 days (%s)\n", ppm[i], day, day * 30,
               names[i]);
    }
    return 0;
}
