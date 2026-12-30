#include <stdio.h>
#include "larger.h"

int largest_of_three(int a, int b, int c);

int main(void)
{
    printf("%d %d\n", larger(3, 8), largest_of_three(4, 9, 2));
    return 0;
}
