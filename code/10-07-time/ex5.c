#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { DAY = 24 * 60 * 60 };

struct date {
    unsigned year;
    unsigned month;                     /* 1 to 12 */
    unsigned day;                       /* 1 to 31 */
};

static bool parse_u32(const char *text, uint32_t *result)
{
    if (!isdigit((unsigned char)text[0])) {
        return false;
    }

    char *end = NULL;

    errno = 0;
    unsigned long long n = strtoull(text, &end, 10);

    if (*end != '\0' || errno == ERANGE || n > UINT32_MAX) {
        return false;
    }
    *result = (uint32_t)n;
    return true;
}

static bool is_leap(unsigned year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static unsigned days_in_month(unsigned year, unsigned month)
{
    static const unsigned char days[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };

    return month == 2 && is_leap(year) ? 29u : days[month - 1];
}

/* days: since 1 January 1970 */
static struct date to_date(uint32_t days)
{
    struct date d = {.year = 1970, .month = 1};

    while (days >= (is_leap(d.year) ? 366u : 365u)) {
        days -= is_leap(d.year) ? 366u : 365u;
        d.year++;
    }
    while (days >= days_in_month(d.year, d.month)) {
        days -= days_in_month(d.year, d.month);
        d.month++;
    }
    d.day = days + 1u;
    return d;
}

int main(int argc, char *argv[])
{
    uint32_t seconds = 0;

    if (argc != 2 || !parse_u32(argv[1], &seconds)) {
        fprintf(stderr, "Usage: ex5 SECONDS (0 to 4294967295)\n");
        return 2;
    }

    struct date d = to_date(seconds / DAY);
    unsigned rest = seconds % DAY;

    printf("%04u-%02u-%02u %02u:%02u:%02u\n", d.year, d.month, d.day,
           rest / 3600u, rest / 60u % 60u, rest % 60u);
    return 0;
}
