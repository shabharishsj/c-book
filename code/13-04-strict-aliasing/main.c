#include <stdio.h>

int both(int *count, float *price);

int main(void)
{
    int n = 0;

    printf("%d\n", both(&n, (float *)&n));
    return 0;
}
