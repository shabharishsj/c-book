#include <limits.h>
#include <stdarg.h>
#include <stdio.h>

static void put(char c)
{
    putchar(c);
}

static void put_string(const char *s)
{
    while (*s != '\0') {
        put(*s++);
    }
}

static void put_unsigned(unsigned n, unsigned base)
{
    char digits[32] = "";               /* enough for base 2 as well */
    int count = 0;

    do {
        digits[count++] = "0123456789abcdef"[n % base];
        n /= base;
    } while (n != 0);
    while (count > 0) {
        put(digits[--count]);
    }
}

static void put_signed(int n)
{
    if (n < 0) {
        put('-');
        put_unsigned(0u - (unsigned)n, 10);
    } else {
        put_unsigned((unsigned)n, 10);
    }
}

static void tiny_printf(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    for (const char *p = format; *p != '\0'; p++) {
        if (*p != '%' || p[1] == '\0') {
            put(*p);
            continue;
        }
        p++;
        switch (*p) {
        case 'd':
            put_signed(va_arg(args, int));
            break;
        case 'u':
            put_unsigned(va_arg(args, unsigned), 10);
            break;
        case 'x':
            put_unsigned(va_arg(args, unsigned), 16);
            break;
        case 'c':
            put((char)va_arg(args, int));
            break;
        case 's':
            put_string(va_arg(args, const char *));
            break;
        case '%':
            put('%');
            break;
        default:
            put('%');
            put(*p);
            break;
        }
    }
    va_end(args);
}

int main(void)
{
    tiny_printf("%d %d %d\n", 0, -42, INT_MIN);
    tiny_printf("%u 0x%x\n", 4294967295u, 0xBEEFu);
    tiny_printf("%s, %c, 100%%\n", "text", 'z');
    tiny_printf("%q %\n");
    return 0;
}
