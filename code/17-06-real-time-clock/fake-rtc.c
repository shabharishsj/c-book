#include "rtc.h"

/* 31 December 2026, 23:59:59. After the first read, a second passes. */
static bool new_year;

static void after_read(void)
{
    new_year = true;
}

uint32_t rtc_read_time(void)
{
    uint32_t value = new_year ? 0x000000 : 0x235959;

    after_read();
    return value;
}

uint32_t rtc_read_date(void)
{
    uint32_t value = new_year ? 0x270101 : 0x261231;

    after_read();
    return value;
}
