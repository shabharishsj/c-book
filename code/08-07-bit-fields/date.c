#include <stdio.h>

struct date {
    unsigned int day : 5;       /* 0 to 31 */
    unsigned int month : 4;     /* 0 to 15 */
    unsigned int year : 12;     /* 0 to 4095 */
};

int main(void)
{
    struct date d = {.day = 24, .month = 12, .year = 2026};

    d.day++;
    printf("%d-%02d-%02d in %zu bytes\n", d.year, d.month, d.day, sizeof d);
    return 0;
}
