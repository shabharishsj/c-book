#include <stdio.h>

int main(void)
{
    int x = 3;
    int y = 4;
    const int *p = &x;
    int *const q = &y;

    x = 5;
    *q = *p + 1;
    p = &x;
    y = y + 10;
    printf("%d %d %d %d\n", x, y, *p, *q);
    return 0;
}
