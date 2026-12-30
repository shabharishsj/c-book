#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {    /* the manners of the user */
        return 1;
    }
    setlocale(LC_NUMERIC, "C");             /* but numbers with a point */

    time_t moment = 1800000000;
    const struct tm *utc = gmtime(&moment);
    char day[40] = "";

    if (utc != NULL && strftime(day, sizeof day, "%A", utc) > 0) {
        printf("%s\n", day);
    }
    printf("target = %.1f, read: %g\n", 21.5, strtod("21.5", NULL));

    setlocale(LC_NUMERIC, "");              /* one line for the screen */
    printf("%.1f\n", 21.5);
    setlocale(LC_NUMERIC, "C");
    return 0;
}
