#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

/* false if the text did not fit. Then it is cut off. */
__attribute__((format(printf, 3, 4)))
static bool build(char *out, size_t size, const char *format, ...)
{
    va_list args;

    va_start(args, format);

    int length = vsnprintf(out, size, format, args);

    va_end(args);
    return length >= 0 && (size_t)length < size;
}

int main(void)
{
    char name[12] = "";

    for (int number = 9; number <= 2000; number *= 11) {
        bool ok = build(name, sizeof name, "photo%d.jpg", number);

        printf("%-12s %s\n", name, ok ? "" : "(cut off)");
    }
    return 0;
}
