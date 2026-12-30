#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *p = "12 -7  30 x 5";
    long sum = 0;

    for (;;) {
        char *end = NULL;
        long n = strtol(p, &end, 10);

        if (end == p) {
            break;
        }
        sum += n;
        p = end;
    }
    printf("sum %ld, stopped at [%s]\n", sum, p);
    return 0;
}
