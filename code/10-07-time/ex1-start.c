#include <stdio.h>
#include <time.h>

int main(void)
{
    struct tm date = {
        .tm_year = 128, .tm_mon = 1, .tm_mday = 28, .tm_hour = 12, .tm_isdst = -1
    };
    char text[20] = "";

    date.tm_mday += 2;
    if (mktime(&date) == (time_t)-1) {
        return 1;
    }
    strftime(text, sizeof text, "%F", &date);
    printf("%s\n", text);
    return 0;
}
