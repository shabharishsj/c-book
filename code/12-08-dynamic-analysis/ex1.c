#include <stdio.h>

static void explain(int after, int region, int size)
{
    printf("%d elements, index %d\n", region / size, (region + after) / size);
}

int main(void)
{
    explain(0, 40, 4);
    explain(8, 40, 4);
    explain(16, 24, 8);
    return 0;
}
