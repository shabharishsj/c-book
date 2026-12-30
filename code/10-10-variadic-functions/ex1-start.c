#include <stdarg.h>
#include <stdio.h>

static int mystery(int first, ...)
{
    va_list args;
    int result = 0;

    va_start(args, first);
    for (int n = first; n != 0; n = va_arg(args, int)) {
        result = n;
    }
    va_end(args);
    return result;
}

int main(void)
{
    printf("%d\n", mystery(4, 9, 2, 0));
    printf("%d\n", mystery(5, 0, 7, 0));
    return 0;
}
