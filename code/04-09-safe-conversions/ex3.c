#include <stdint.h>
#include <stdio.h>

int16_t to_height(double metres)
{
    if (!(metres >= -500.0 && metres <= INT16_MAX)) {
        return -999;
    }
    return (int16_t)(metres < 0.0 ? metres - 0.5 : metres + 0.5);
}

int main(void)
{
    printf("%d\n", to_height(8848.86));
    printf("%d\n", to_height(400000.0));
    printf("%d\n", to_height(-1000.0));
    printf("%d\n", to_height(-3.4));
    return 0;
}
