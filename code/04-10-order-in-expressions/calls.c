#include <stdio.h>

int number(int n)
{
    printf("[%d] ", n);
    return n;
}

int main(void)
{
    int result = number(1) + number(2) * number(3);

    printf("\n%d\n", result);
    return 0;
}
