#include <stdio.h>
#include <string.h>
#include <time.h>

#define READINGS 20000
#define WINDOW     100

static int readings[READINGS];
static int slow[READINGS];
static int fast[READINGS];

static void smooth_slow(int *out)
{
    for (int i = 0; i < READINGS; i++) {
        int from = i >= WINDOW ? i - WINDOW + 1 : 0;
        int sum = 0;

        for (int k = from; k <= i; k++) {
            sum += readings[k];
        }
        out[i] = sum / (i - from + 1);
    }
}

/* The sum moves along: one value comes in, one goes out. */
static void smooth_fast(int *out)
{
    int sum = 0;

    for (int i = 0; i < READINGS; i++) {
        sum += readings[i];
        if (i >= WINDOW) {
            sum -= readings[i - WINDOW];
        }
        out[i] = sum / (i < WINDOW ? i + 1 : WINDOW);
    }
}

/* The best of 50 runs, in microseconds. */
static double best_us(void (*function)(int *), int *out)
{
    double best = 1e9;

    for (int round = 0; round < 50; round++) {
        struct timespec a;
        struct timespec b;

        timespec_get(&a, TIME_UTC);
        function(out);
        timespec_get(&b, TIME_UTC);

        double needed = (double)(b.tv_sec - a.tv_sec) * 1e6
                        + (double)(b.tv_nsec - a.tv_nsec) / 1e3;

        best = needed < best ? needed : best;
    }
    return best;
}

int main(void)
{
    for (int i = 0; i < READINGS; i++) {
        readings[i] = 200 + i * 37 % 50;
    }

    double t_slow = best_us(smooth_slow, slow);
    double t_fast = best_us(smooth_fast, fast);

    printf("same result: %s\n", memcmp(slow, fast, sizeof slow) == 0 ? "yes" : "NO");
    printf("%.0f us, now %.0f us\n", t_slow, t_fast);
    return 0;
}
