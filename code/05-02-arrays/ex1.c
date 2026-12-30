#include <stdio.h>

int main(void)
{
    int a[5] = {1, 2};

    a[2] = a[0] + a[1];
    a[a[1]] = 9;
    a[4]++;

    for (int i = 0; i < 5; i++) {
        printf("%d ", a[i]);
    }
    printf("\n");
    return 0;
}
