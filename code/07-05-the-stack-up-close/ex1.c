#include <stdio.h>

void dive(int n)
{
    int here = n * 10;

    printf("%d ", here);
    if (n < 3) {
        dive(n + 1);
    }
}

int main(void)
{
    dive(1);
    printf("\n");
    return 0;
}
