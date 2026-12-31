#ifndef RTC_H
#define RTC_H

#include <stdbool.h>
#include <stdint.h>

/* The registers. On the PC, fake-rtc.c answers. */
uint32_t rtc_read_time(void);
uint32_t rtc_read_date(void);

struct moment {
    unsigned int year;                  /* 2000 to 2099 */
    unsigned int month;
    unsigned int day;
    unsigned int hour;
    unsigned int minute;
    unsigned int second;
};

/* All six values from the same moment. */
struct moment rtc_now(void);

#endif
