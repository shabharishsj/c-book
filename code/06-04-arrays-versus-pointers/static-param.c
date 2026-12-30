#include <stdio.h>

int first_three(const int list[static 3])
{
    return list[0] + list[1] + list[2];
}

int main(void)
{
    const int a[4] = {1, 2, 3, 4};

    printf("%d\n", first_three(a));
    return 0;
}
