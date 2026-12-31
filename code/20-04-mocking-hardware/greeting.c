#include <time.h>

const char *greeting(void);

const char *greeting(void)
{
    time_t now = time(NULL);
    const struct tm *t = gmtime(&now);

    if (t == NULL) {
        return "hello";
    }
    return t->tm_hour < 12 ? "good morning" : "good afternoon";
}
