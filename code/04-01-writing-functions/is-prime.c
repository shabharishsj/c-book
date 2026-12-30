#include <stdbool.h>
#include <stdio.h>

bool is_prime(int number)
{
    if (number < 2) {
        return false;
    }
    for (int i = 2; i <= number / i; i++) {
        if (number % i == 0) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    for (int n = 90; n <= 110; n++) {
        if (is_prime(n)) {
            printf("%d ", n);
        }
    }
    printf("\n");
    return 0;
}
