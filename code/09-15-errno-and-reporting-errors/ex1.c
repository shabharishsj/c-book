#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    long a = strtol("99999999999999999999", NULL, 10);

    errno = 0;

    long b = strtol("42", NULL, 10);

    (void)a;
    if (errno == ERANGE) {
        printf("b is out of range: %ld\n", b);
    } else {
        printf("b is fine: %ld\n", b);
    }
    return 0;
}
