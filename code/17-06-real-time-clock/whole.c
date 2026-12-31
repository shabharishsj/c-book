#include <stdio.h>
#include "rtc.h"

int main(void)
{
    struct moment m = rtc_now();

    printf("%u-%02u-%02u %02u:%02u:%02u\n", m.year, m.month, m.day, m.hour, m.minute,
           m.second);
    return 0;
}
