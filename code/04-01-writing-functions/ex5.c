#include <stdbool.h>
#include <stdio.h>

int divisor_sum(int number)
{
    int sum = 0;

    for (int i = 1; i <= number / 2; i++) {
        if (number % i == 0) {
            sum += i;
        }
    }
    return sum;
}

bool is_perfect(int number)
{
    return number > 1 && divisor_sum(number) == number;
}

void print_divisors(int number)
{
    printf("%d = 1", number);
    for (int i = 2; i <= number / 2; i++) {
        if (number % i == 0) {
            printf(" + %d", i);
        }
    }
    printf("\n");
}

int main(void)
{
    for (int n = 1; n <= 10000; n++) {
        if (is_perfect(n)) {
            print_divisors(n);
        }
    }
    return 0;
}
