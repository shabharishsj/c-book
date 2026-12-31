/* BROKEN - do not copy */
#include <math.h>
#include <stdio.h>
#include <time.h>

int main(void)
{
    clock_t start = clock();

    for (int i = 0; i < 100000000; i++) {
        double x = i * 0.5;

        (void)(x * x);
    }
    printf("%.0f ms\n", 1000.0 * (double)(clock() - start) / CLOCKS_PER_SEC);
    return 0;
}
