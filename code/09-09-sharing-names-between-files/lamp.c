#include <stdio.h>
#include "config.h"                 /* 3. everybody who uses it includes the header */

int main(void)
{
    config_brightness += 10;
    printf("%d\n", config_brightness);
    return 0;
}
