#include <stdio.h>
#include "brightness.h"

int main(void)
{
    brightness_set(brightness_get() + 80);
    printf("%d\n", brightness_get());
    return 0;
}
