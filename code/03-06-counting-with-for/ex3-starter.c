#include <stdio.h>

int main(void)
{
    int product = 0;

    for (int i = 1; i < 5; i + 1) {
        product *= i;
    }

    printf("5! = %d\n", product);
    return 0;
}
