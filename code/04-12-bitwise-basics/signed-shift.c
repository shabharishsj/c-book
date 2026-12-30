#include <stdio.h>

int main(void)
{
    printf("%d %d\n", -7 / 2, -7 >> 1);
    printf("%u\n", 4294967289U >> 1);
    return 0;
}
