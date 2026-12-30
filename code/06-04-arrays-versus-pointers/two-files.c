#include <stdio.h>

extern int *numbers;    /* defined in data.c */

int main(void)
{
    printf("start\n");
    printf("%d\n", numbers[0]);
    return 0;
}
