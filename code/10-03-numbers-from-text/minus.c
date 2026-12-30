#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *end = NULL;

    errno = 0;
    unsigned long n = strtoul("-1", &end, 10);

    printf("%lu\nerror: %s, left over [%s]\n", n,
           errno == ERANGE ? "yes" : "no", end);
    return 0;
}
