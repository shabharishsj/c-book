#include <stdbool.h>
#include <stdio.h>

bool is_prime(int n);
int next_prime(int n);

int main(void)
{
    int number = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1 || number < 0 || number > 1000000) {
        return 1;
    }

    int p = number;
    for (int i = 1; i <= 3; i++) {
        p = next_prime(p);
        printf(i < 3 ? "%d " : "%d\n", p);
    }
    printf("after %d\n", number);
    return 0;
}

bool is_prime(int n)
{
    if (n < 2) {
        return false;
    }
    for (int i = 2; i <= n / i; i++) {
        if (n % i == 0) {
            return false;
        }
    }
    return true;
}

int next_prime(int n)
{
    do {
        n++;
    } while (!is_prime(n));
    return n;
}
