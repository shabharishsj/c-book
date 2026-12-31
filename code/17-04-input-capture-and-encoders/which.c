#include <stdio.h>

int main(void)
{
    const double signals[] = {2, 50, 1000, 20000, 400000};

    printf("signal in Hz   error by period   error by counting\n");
    for (int i = 0; i < 5; i++) {
        double period = 1e6 / signals[i];               /* in microseconds */

        printf("%12.0f %15.4f %% %17.4f %%\n", signals[i], 100 / period, 100 / signals[i]);
    }
    return 0;
}
