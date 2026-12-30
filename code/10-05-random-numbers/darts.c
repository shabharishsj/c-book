#include <stdio.h>
#include <stdlib.h>

static double random_unit(void)
{
    return rand() / (RAND_MAX + 1.0);
}

int main(void)
{
    long inside = 0;
    long thrown = 0;

    srand(1);
    for (long target = 100; target <= 10000000; target *= 100) {
        while (thrown < target) {
            double x = random_unit();
            double y = random_unit();

            inside += x * x + y * y < 1.0;
            thrown++;
        }
        printf("%8ld darts: pi is about %.4f\n", thrown,
               4.0 * (double)inside / (double)thrown);
    }
    return 0;
}
