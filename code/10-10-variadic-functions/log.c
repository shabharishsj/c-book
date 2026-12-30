#include <stdarg.h>
#include <stdio.h>

__attribute__((format(printf, 2, 3)))
static void log_line(const char *level, const char *format, ...)
{
    va_list args;

    printf("[%-5s] ", level);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

int main(void)
{
    log_line("INFO", "started");
    log_line("WARN", "battery at %d%%", 8);
    log_line("ERROR", "%s: %.1f degrees is too hot", "kitchen", 61.25);
    return 0;
}
