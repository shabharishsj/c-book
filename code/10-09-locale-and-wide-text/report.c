#include <locale.h>
#include <stdio.h>
#include <time.h>

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        fprintf(stderr, "This language is not installed.\n");
        return 1;
    }

    time_t moment = 1800000000;
    const struct tm *utc = gmtime(&moment);
    char text[60] = "";

    if (utc == NULL || strftime(text, sizeof text, "%A, %d %B %Y", utc) == 0) {
        return 1;
    }
    printf("%s: %.1f degrees\n", text, 21.5);
    return 0;
}
