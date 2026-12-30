#include <stdio.h>

int main(void)
{
    int i = 3;
    int a = i++ + i++;

    i = i++ + 1;
    printf("%d %d\n", a, i);
    printf("%d %d\n", i, i++);
    return 0;
}
