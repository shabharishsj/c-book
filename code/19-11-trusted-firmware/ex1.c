#include <stdio.h>

enum { N = 33, PUBLIC_KEY = 3, PRIVATE_KEY = 7 };

static int power(int base, int exponent)
{
    int result = 1;

    for (int i = 0; i < exponent; i++) {
        result = result * base % N;
    }
    return result;
}

int main(void)
{
    int hash = 5;
    int signature = power(hash, PRIVATE_KEY);

    printf("signature %d\n", signature);
    printf("back %d\n", power(signature, PUBLIC_KEY));
    printf("forged %d\n", power(signature + 1, PUBLIC_KEY));
    return 0;
}
