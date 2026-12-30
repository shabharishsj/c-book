#include <stdio.h>

int main(void)
{
    printf("%d\n", 0.5 + 0.25 == 0.75);
    printf("%d\n", 0.1 + 0.2 == 0.2 + 0.1);
    printf("%d\n", 3 * 0.5 == 1.5);
    printf("%d\n", 1e16 + 2.0 == 1e16);
    return 0;
}
