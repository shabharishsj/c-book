#include <stdio.h>

int main(void)
{
    int left = 40;
    int right = 65;
    int *winner = left > right ? &left : &right;

    printf("The winner has %d points", *winner);
    *winner += 10;
    printf(" and gets 10 more.\n");
    printf("%d %d\n", left, right);
    return 0;
}
