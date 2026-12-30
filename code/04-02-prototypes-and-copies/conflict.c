#include <stdio.h>

double half(int n);

int main(void)
{
    printf("%.1f\n", half(5));
    return 0;
}

int half(int n)
{
    return n / 2;
}
