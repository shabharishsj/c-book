#include <stdio.h>

int area(width, height)
    int width;
    int height;
{
    return width * height;
}

int main(void)
{
    printf("%d\n", area(3, 4));
    return 0;
}
