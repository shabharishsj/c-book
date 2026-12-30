#include <stdio.h>

int main(void)
{
    int a = 42;
    int b = 17;
    int apples = 1;

    int larger = a > b ? a : b;

    printf("larger: %d\n", larger);
    printf("%d %s\n", apples, apples == 1 ? "apple" : "apples");
    return 0;
}
