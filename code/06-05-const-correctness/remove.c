#include <stdio.h>

int main(void)
{
    const int table[3] = {1, 2, 3};
    int *p = table;

    printf("%d\n", p[0]);
    return 0;
}
