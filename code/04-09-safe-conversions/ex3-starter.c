#include <stdint.h>
#include <stdio.h>

int16_t to_height(double metres)
{
    int16_t height = (int16_t)(metres + 0.5);

    if (height > INT16_MAX || height < 500) {
        return -999;
    }
    return height;
}

int main(void)
{
    printf("%d\n", to_height(8848.86));
    printf("%d\n", to_height(400000.0));
    printf("%d\n", to_height(-1000.0));
    printf("%d\n", to_height(-3.4));
    return 0;
}
