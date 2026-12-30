#include <stdio.h>

int main(void)
{
    int sweets = 23;
    int children = 7;

    printf("sum:        %d\n", sweets + children);
    printf("difference: %d\n", sweets - children);
    printf("product:    %d\n", sweets * children);
    printf("each gets:  %d\n", sweets / children);
    printf("left over:  %d\n", sweets % children);
    return 0;
}
