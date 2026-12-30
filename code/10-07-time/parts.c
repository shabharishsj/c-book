#include <stdio.h>
#include <time.h>

int main(void)
{
    time_t moment = 1800000000;
    const struct tm *utc = gmtime(&moment);

    if (utc == NULL) {
        return 1;
    }
    printf("tm_year %d, tm_mon %d, tm_mday %d\n",
           utc->tm_year, utc->tm_mon, utc->tm_mday);
    printf("tm_hour %d, tm_min %d, tm_sec %d\n",
           utc->tm_hour, utc->tm_min, utc->tm_sec);
    printf("tm_wday %d, tm_yday %d\n", utc->tm_wday, utc->tm_yday);
    printf("%04d-%02d-%02d\n",
           utc->tm_year + 1900, utc->tm_mon + 1, utc->tm_mday);
    return 0;
}
