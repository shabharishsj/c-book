#include <stdio.h>

int main(void)
{
    int n = 3;

again:
    printf("%d\n", n);
    n--;
    if (n > 0) {
        goto again;
    }
    return 0;
}
