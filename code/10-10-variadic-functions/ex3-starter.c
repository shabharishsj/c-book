#include <stdarg.h>
#include <stdio.h>

/* The average of count numbers. 0 if there are none. */
static double average(int count, ...)
{
    va_list args;
    int total = 0;

    va_start(args, count);
    for (int i = 0; i <= count; i++) {
        total += (int)va_arg(args, double);
    }
    return total / (double)count;
}

int main(void)
{
    printf("%.1f\n", average(3, 1, 2.5, 4));
    printf("%.1f\n", average(0));
    return 0;
}
