#include <stdarg.h>
#include <stdio.h>

/* The average of count numbers, all of them double. 0 if there are none. */
static double average(int count, ...)
{
    va_list args;
    double total = 0.0;

    if (count <= 0) {
        return 0.0;
    }
    va_start(args, count);
    for (int i = 0; i < count; i++) {
        total += va_arg(args, double);
    }
    va_end(args);
    return total / count;
}

int main(void)
{
    printf("%.1f\n", average(3, 1.0, 2.5, 4.0));
    printf("%.1f\n", average(0));
    return 0;
}
