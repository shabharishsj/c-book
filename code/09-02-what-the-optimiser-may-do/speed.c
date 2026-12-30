#include <stdio.h>
#include <time.h>

enum { N = 10000000 };

static int numbers[N];

int main(void)
{
    long long total = 0;

    for (int i = 0; i < N; i++) {
        numbers[i] = i % 10;
    }

    clock_t start = clock();

    for (int round = 0; round < 100; round++) {
        for (int i = 0; i < N; i++) {
            total += numbers[i] ^ round;
        }
    }
    printf("%lld in %.2f s\n", total, (double)(clock() - start) / CLOCKS_PER_SEC);
    return 0;
}
