#include <stdio.h>

int main(void)
{
    for (int low = 1, high = 6; low < high; low++, high--) {
        printf("%d-%d ", low, high);
    }
    printf("\n");

    int n = 1000;
    int digits = 1;
    for (; n >= 10; n /= 10) {
        digits++;
    }
    printf("%d digits\n", digits);
    return 0;
}
