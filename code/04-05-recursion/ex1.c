#include <stdio.h>

void mirror(int n)
{
    if (n == 4) {
        printf("%d ", n);
        return;
    }
    printf("%d ", n);
    mirror(n + 1);
    printf("%d ", n);
}

int main(void)
{
    mirror(1);
    printf("\n");
    return 0;
}
