#include <stdio.h>
#include <time.h>

static void print_line(const char *label, time_t moment)
{
    const struct tm *utc = gmtime(&moment);
    char text[40] = "";

    if (utc != NULL && strftime(text, sizeof text, "%d %B %Y %H:%M", utc) > 0) {
        printf("%10s %s\n", label, text);
    }
}

int main(void)
{
    time_t from = 1800000000;
    time_t to = from + 30 * 60 * 60;

    print_line("valid from", from);
    print_line("to", to);
    return 0;
}
