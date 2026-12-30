#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    int count = 0;

    for (int candidate = 2; candidate <= 50; candidate++) {
        bool is_prime = true;

        for (int i = 2; i < candidate; i++) {
            if (candidate % i == 0) {
                is_prime = false;
                break;
            }
        }

        if (is_prime) {
            printf("%d ", candidate);
            count++;
        }
    }

    printf("\n%d primes\n", count);
    return 0;
}
