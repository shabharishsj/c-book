#include <stdio.h>

void dive(int n)
{
    int here = n * 10;

    if (n < 3) {
        dive(n + 1);
    }
    printf("%d ", here);
}

int main(void)
{
    dive(1);
    printf("\n");
    return 0;
}
