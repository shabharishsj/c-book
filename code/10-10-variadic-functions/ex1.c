#include <stdarg.h>
#include <stdio.h>

/* The largest of the numbers. The list ends with 0. */
static int largest(int first, ...)
{
    va_list args;
    int result = first;

    va_start(args, first);
    for (int n = first; n != 0; n = va_arg(args, int)) {
        if (n > result) {
            result = n;
        }
    }
    va_end(args);
    return result;
}

int main(void)
{
    printf("%d\n", largest(4, 9, 2, 0));
    printf("%d\n", largest(5, 0, 7, 0));
    return 0;
}
