#include <stdio.h>

void log_line(const char *text)
{
    static char history[4000];
    static size_t used = 0;

    used += (size_t)snprintf(history + used, sizeof history - used, "%s\n", text);
    if (used >= sizeof history) {
        used = 0;
    }
    puts(text);
}
