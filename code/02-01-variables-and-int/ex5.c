#include <stdio.h>

int main(void)
{
    int red = 7;
    int blue = 4;

    int saved = red;
    red = blue;
    blue = saved;

    printf("red %d, blue %d\n", red, blue);
    return 0;
}
