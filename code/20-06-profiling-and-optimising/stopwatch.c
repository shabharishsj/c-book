#include <stdio.h>
#include <time.h>

#define VALUES 100000
#define ROUNDS    200

static int values[VALUES];
static volatile long result;            /* somebody "uses" the result */

static double now_us(void)
{
    struct timespec t;

    timespec_get(&t, TIME_UTC);
    return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
}

static long sum_of(const int *v, int count)
{
    long sum = 0;

    for (int i = 0; i < count; i++) {
        sum += v[i] % 7;
    }
    return sum;
}

int main(void)
{
    double best = 1e9;
    double worst = 0.0;

    for (int i = 0; i < VALUES; i++) {
        values[i] = i;
    }
    for (int round = 0; round < ROUNDS; round++) {
        double start = now_us();

        result = sum_of(values, VALUES);

        double needed = now_us() - start;

        best = needed < best ? needed : best;
        worst = needed > worst ? needed : worst;
    }
    printf("best %.0f us, worst %.0f us\n", best, worst);
    return 0;
}
