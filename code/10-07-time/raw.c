#include <stdio.h>
#include <time.h>

int main(void)
{
    time_t moment = 1800000000;
    const struct tm *utc = gmtime(&moment);

    if (utc == NULL) {
        return 1;
    }
    printf("%d.%d.20%d\n", utc->tm_mday, utc->tm_mon, utc->tm_year);
    return 0;
}
