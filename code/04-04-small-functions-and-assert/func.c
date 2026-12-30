#include <stdio.h>

int area(int width, int height)
{
    printf("[%s] width %d, height %d\n", __func__, width, height);
    return width * height;
}

int main(void)
{
    printf("[%s] %d\n", __func__, area(3, 4));
    return 0;
}
