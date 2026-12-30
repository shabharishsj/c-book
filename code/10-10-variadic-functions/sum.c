#include <stdarg.h>
#include <stdio.h>

static int sum(int count, ...)
{
    va_list args;
    int total = 0;

    va_start(args, count);
    for (int i = 0; i < count; i++) {
        int value = va_arg(args, int);

        total += value;
    }
    va_end(args);
    return total;
}

int main(void)
{
    printf("%d\n", sum(2, 10, 20));
    printf("%d\n", sum(5, 1, 2, 3, 4, 5));
    printf("%d\n", sum(0));
    return 0;
}
