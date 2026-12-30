#include <stdio.h>

int first_value(void)
{
    return 5;
}

int main(void)
{
    static int n = first_value();

    printf("%d\n", n);
    return 0;
}
