#include <stdio.h>

int main(void)
{
    const double clocks[] = {25e6, 8e6, 1e6};
    const double rates[] = {9600, 115200, 921600};

    for (int c = 0; c < 3; c++) {
        for (int r = 0; r < 3; r++) {
            int divider = (int)(clocks[c] / rates[r] + 0.5);

            if (divider == 0) {
                printf("%8.0f Hz, %6.0f baud: impossible\n", clocks[c], rates[r]);
                continue;
            }

            double real = clocks[c] / divider;

            printf("%8.0f Hz, %6.0f baud: divider %4d, error %+.2f %%\n", clocks[c],
                   rates[r], divider, (real / rates[r] - 1) * 100);
        }
    }
    return 0;
}
