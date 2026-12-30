#include <stdio.h>

int main(void)
{
    int a[3] = {10, 20, 30};
    int *p = a;

    printf("%d\n", *p + 1);
    printf("%d\n", *(p + 1));
    return 0;
}
