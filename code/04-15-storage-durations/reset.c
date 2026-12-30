#include <stdio.h>

int next_number(void)
{
    static int number;

    number = 0;
    number++;
    return number;
}

int main(void)
{
    next_number();
    next_number();
    printf("%d\n", next_number());
    return 0;
}
