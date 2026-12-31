#include <stdio.h>
#include "bcd.h"
#include "rtc.h"

int main(void)
{
    uint32_t time = rtc_read_time();            /* BROKEN - do not copy */
    uint32_t date = rtc_read_date();

    printf("20%02u-%02u-%02u %02u:%02u:%02u\n", from_bcd(date >> 16), from_bcd(date >> 8),
           from_bcd(date), from_bcd(time >> 16), from_bcd(time >> 8), from_bcd(time));
    return 0;
}
