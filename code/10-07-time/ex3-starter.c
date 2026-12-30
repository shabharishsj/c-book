#include <stdio.h>
#include <time.h>

int main(void)
{
    time_t from = 1800000000;
    time_t to = from + 30 * 60;
    const struct tm *a = gmtime(&from);
    const struct tm *b = gmtime(&to);
    char text[16] = "";

    if (a == NULL || b == NULL) {
        return 1;
    }
    strftime(text, sizeof text, "%d %B %Y %H:%M", a);
    printf("valid from %s\n", text);
    strftime(text, sizeof text, "%d %B %Y %H:%M", b);
    printf("        to %s\n", text);
    return 0;
}
