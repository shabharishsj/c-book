#include <stdarg.h>
#include <stdio.h>

static double add(int count, ...)
{
    va_list args;
    double total = 0.0;

    va_start(args, count);
    for (int i = 0; i < count; i++) {
        total += va_arg(args, float);
    }
    va_end(args);
    return total;
}

int main(void)
{
    printf("%.1f\n", add(2, 1.5, 2.5));
    return 0;
}
