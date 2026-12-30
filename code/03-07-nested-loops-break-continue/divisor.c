#include <stdio.h>

int main(void)
{
    int number = 91;
    int divisor = 0;

    for (int i = 2; i < number; i++) {
        if (number % i == 0) {
            divisor = i;
            break;
        }
    }

    if (divisor == 0) {
        printf("%d is a prime number.\n", number);
    } else {
        printf("%d can be divided by %d.\n", number, divisor);
    }
    return 0;
}
