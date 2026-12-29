#include <stdio.h>

int main(void)
{
    int first = 10;
    int second = first;

    first = 99;

    printf("first is %d\n", first);
    printf("second is %d\n", second);
    return 0;
}
