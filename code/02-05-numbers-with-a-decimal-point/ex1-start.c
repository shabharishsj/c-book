#include <stdio.h>

int main(void)
{
    printf("%.2f\n", 5 / 4.0);
    printf("%.2f\n", (double)5 / 4);
    printf("%.2f\n", (double)(5 / 4));
    printf("%d\n", (int)2.75 + 1);
    return 0;
}
