#include <stdbool.h>
#include <stdio.h>

enum { LIMIT = 100 };

int main(void)
{
    bool crossed[LIMIT + 1] = {false};
    int primes = 0;

    for (int n = 2; n <= LIMIT; n++) {
        if (crossed[n]) {
            continue;
        }
        printf("%d ", n);
        primes++;
        for (int k = 2 * n; k <= LIMIT; k += n) {
            crossed[k] = true;
        }
    }
    printf("\n%d primes\n", primes);
    return 0;
}
