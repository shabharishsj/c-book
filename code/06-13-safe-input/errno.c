#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    errno = 0;
    long n = strtol("99999999999999999999", NULL, 10);

    printf("largest value: %d, ERANGE: %d\n", n == LONG_MAX, errno == ERANGE);

    n = strtol("5", NULL, 10);
    printf("value %ld, errno still ERANGE: %d\n", n, errno == ERANGE);
    return 0;
}
