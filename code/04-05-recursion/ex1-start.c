#include <stdio.h>

void mirror(int n)
{
    if (n > 3) {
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
