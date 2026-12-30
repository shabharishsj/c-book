#include <stdio.h>

int main(void)
{
    float f = 1.0F;
    void *p = &f;
    int *n = p;

    printf("%d\n", *n);
    return 0;
}
