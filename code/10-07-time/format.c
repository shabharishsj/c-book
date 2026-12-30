#include <stdio.h>
#include <time.h>

int main(void)
{
    const char *const formats[] = {
        "%F %T", "%A, %d %B %Y", "%H:%M", "day %j of %Y", "%FT%TZ"
    };
    time_t moment = 1800000000;
    const struct tm *utc = gmtime(&moment);

    if (utc == NULL) {
        return 1;
    }
    for (int i = 0; i < 5; i++) {
        char text[40] = "";

        if (strftime(text, sizeof text, formats[i], utc) > 0) {
            printf("%-14s %s\n", formats[i], text);
        }
    }
    return 0;
}
