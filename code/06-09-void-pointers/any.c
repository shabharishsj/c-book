#include <stdio.h>

int main(void)
{
    int n = 42;
    double d = 1.5;
    void *p = &n;

    int *back = p;
    printf("%d\n", *back);

    p = &d;
    double *also_back = p;
    printf("%.1f\n", *also_back);
    return 0;
}
