#include <stdio.h>

int main(void)
{
    int n = 42;
    void *p = &n;

    printf("%d\n", *p);
    p = p + 1;
    return 0;
}
