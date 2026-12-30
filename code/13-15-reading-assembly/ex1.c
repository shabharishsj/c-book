#include <stdio.h>

static int smaller(int a, int b)
{
    if (a < b) {
        return a;
    }
    return b;
}

int main(void)
{
    printf("%d\n", smaller(3, 9));
    printf("%d\n", smaller(9, 3));
    return 0;
}
