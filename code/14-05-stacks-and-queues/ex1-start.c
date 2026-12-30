#include <stdio.h>

int main(void)
{
    int items[10];
    int count = 0;

    items[count++] = 1;
    items[count++] = 2;
    items[count++] = 3;
    int a = items[--count];
    items[count++] = 4;
    int b = items[--count];
    int c = items[--count];

    printf("%d %d %d, left: %d\n", a, b, c, count);
    return 0;
}
