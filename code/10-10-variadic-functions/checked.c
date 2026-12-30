#include <stdarg.h>
#include <stdio.h>

__attribute__((format(printf, 1, 2)))
static void say(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vprintf(format, args);
    va_end(args);
}

int main(void)
{
    say("%d degrees\n", 21.5);
    return 0;
}
