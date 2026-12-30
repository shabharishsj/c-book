#include <stdio.h>

void min_max(int a, int b, int *min, int *max)
{
    if (a < b) {
        *min = a;
        *max = b;
    } else {
        *min = b;
        *max = a;
    }
}

int main(void)
{
    int low = 0;
    int high = 0;

    min_max(8, 3, &low, &high);
    printf("%d %d\n", low, high);
    return 0;
}
