#include <stdio.h>
#include <time.h>

typedef time_t clock_function(void);

static time_t real_clock(void)
{
    return time(NULL);
}

static clock_function *current_clock = real_clock;

static void print_line(const char *text)
{
    char stamp[32] = "";
    time_t now = current_clock();
    const struct tm *utc = gmtime(&now);

    if (utc != NULL) {
        strftime(stamp, sizeof stamp, "%Y-%m-%dT%H:%M:%SZ", utc);
    }
    printf("%s %s\n", stamp, text);
}

/* For the test: 21 June 2027, noon. */
static time_t test_clock(void)
{
    return 1813579200;
}

int main(void)
{
    current_clock = test_clock;
    print_line("started");
    return 0;
}
