#include <stdarg.h>
#include <stdio.h>

#define TRACE(...) trace(__FILE__, __LINE__, __VA_ARGS__)

__attribute__((format(printf, 3, 4)))
static void trace(const char *file, int line, const char *format, ...)
{
    va_list args;

    printf("%s:%d: ", file, line);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

int main(void)
{
    TRACE("start");
    TRACE("x = %d, y = %d", 3, 4);
    return 0;
}
