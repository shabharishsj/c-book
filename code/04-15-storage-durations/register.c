#include <stdio.h>

int main(void)
{
    register int n = 0;

    if (scanf("%d", &n) != 1) {
        return 1;
    }
    printf("%d\n", n);
    return 0;
}
