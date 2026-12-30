#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;
    long n = strtol("0b101", &end, 0);

    printf("%ld, left over [%s]\n", n, end);
    return 0;
}
