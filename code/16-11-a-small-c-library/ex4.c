#include <limits.h>
#include <stdarg.h>
#include <stdio.h>

static void put_text(const char *text)
{
    for (; *text != '\0'; text++) {
        putchar(*text);
    }
}

static void put_number(unsigned int value, unsigned int base)
{
    char digits[sizeof value * CHAR_BIT];
    int count = 0;

    do {
        digits[count] = "0123456789abcdef"[value % base];
        count++;
        value /= base;
    } while (value > 0);
    while (count > 0) {
        count--;
        putchar(digits[count]);
    }
}

static void put_signed(int n)
{
    if (n < 0) {
        putchar('-');
        put_number(0u - (unsigned int)n, 10);
    } else {
        put_number((unsigned int)n, 10);
    }
}

static void tiny_printf(const char *format, ...)
{
    va_list rest;

    va_start(rest, format);
    for (; *format != '\0'; format++) {
        if (*format != '%') {
            putchar(*format);
            continue;
        }
        format++;
        if (*format == '\0') {
            break;
        }
        switch (*format) {
        case 'd':
            put_signed(va_arg(rest, int));
            break;
        case 'u':
            put_number(va_arg(rest, unsigned int), 10);
            break;
        case 'x':
            put_number(va_arg(rest, unsigned int), 16);
            break;
        case 's':
            put_text(va_arg(rest, const char *));
            break;
        case 'c':
            putchar(va_arg(rest, int));
            break;
        case '%':
            putchar('%');
            break;
        default:
            putchar('?');
            break;
        }
    }
    va_end(rest);
}

int main(void)
{
    tiny_printf("%s: %d of %d%%\n", "heating", -5, INT_MIN);
    tiny_printf("%u 0x%x %c\n", UINT_MAX, 0xBEEFu, 'z');
    tiny_printf("[%s] %d %q\n", "", 0);
    tiny_printf("end\n%");
    return 0;
}
