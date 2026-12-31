#include "bcd.h"
#include "rtc.h"

struct moment rtc_now(void)
{
    uint32_t time = 0;
    uint32_t date = 0;

    do {
        time = rtc_read_time();
        date = rtc_read_date();
    } while (rtc_read_time() != time);          /* it has moved on: once more */

    return (struct moment){
        .year = 2000 + from_bcd(date >> 16),
        .month = from_bcd(date >> 8),
        .day = from_bcd(date),
        .hour = from_bcd(time >> 16),
        .minute = from_bcd(time >> 8),
        .second = from_bcd(time)
    };
}
