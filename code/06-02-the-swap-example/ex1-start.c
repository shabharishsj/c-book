#include <stdio.h>

void add_ten(int *p)
{
    *p = *p + 10;
}

int main(void)
{
    int n = 1;

    add_ten(&n);
    add_ten(&n);
    printf("%d\n", n);
    return 0;
}
