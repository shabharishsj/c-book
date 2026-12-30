#include <stdio.h>

int main(void)
{
    int twice(int n)
    {
        return n * 2;
    }

    printf("%d\n", twice(21));
    return 0;
}
