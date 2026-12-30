#include <stdio.h>

int main(void)
{
    int items[10];
    int count = 0;
    int first = 0;

    items[count++] = 1;
    items[count++] = 2;
    items[count++] = 3;
    int a = items[first++];
    items[count++] = 4;
    int b = items[first++];
    int c = items[first++];

    printf("%d %d %d, left: %d\n", a, b, c, count - first);
    return 0;
}
