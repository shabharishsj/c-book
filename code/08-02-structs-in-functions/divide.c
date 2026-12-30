#include <stdio.h>

struct division {
    int quotient;
    int rest;
};

struct division divide(int a, int b)
{
    return (struct division){.quotient = a / b, .rest = a % b};
}

int main(void)
{
    struct division d = divide(17, 5);

    printf("%d, rest %d\n", d.quotient, d.rest);
    return 0;
}
