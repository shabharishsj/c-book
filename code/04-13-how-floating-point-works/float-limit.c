#include <stdio.h>

int main(void)
{
    float f = 16777216.0F;

    printf("%.1f\n", f);
    printf("%.1f\n", f + 1.0F);
    printf("%.1f\n", f + 2.0F);
    return 0;
}
