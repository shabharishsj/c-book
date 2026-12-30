#include <stdio.h>
#include <time.h>

int main(void)
{
    struct tm date = {
        .tm_year = 2027 - 1900, .tm_mon = 1 - 1, .tm_mday = 15,
        .tm_hour = 12, .tm_isdst = -1
    };

    date.tm_mday += 45;                 /* the 60th of January */
    if (mktime(&date) == (time_t)-1) {
        return 1;
    }

    char text[40] = "";

    strftime(text, sizeof text, "%A, %F", &date);
    printf("%s\n", text);
    return 0;
}
