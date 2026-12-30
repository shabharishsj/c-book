#include <stdio.h>
#include <time.h>

int main(void)
{
    struct tm date = {
        .tm_year = 128, .tm_mon = 2, .tm_mday = 0, .tm_hour = 12, .tm_isdst = -1
    };
    char text[20] = "";

    if (mktime(&date) == (time_t)-1) {
        return 1;
    }
    strftime(text, sizeof text, "%d %B %Y", &date);
    printf("%s\n", text);
    return 0;
}
