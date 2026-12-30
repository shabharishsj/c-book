#include <math.h>
#include <stdio.h>
#include <time.h>

int main(void)
{
    time_t moment = 951'782'400;
    struct tm parts = {};

    if (gmtime_r(&moment, &parts) == nullptr) {
        return 1;
    }
    printf("%d-%02d-%02d\n", parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday);
    printf("%d\n", timegm(&parts) == moment);
    printf("%.1f %.1f\n", roundeven(2.5), roundeven(3.5));
    return 0;
}
