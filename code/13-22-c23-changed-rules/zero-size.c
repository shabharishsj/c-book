#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *p = malloc(10);

    if (p == nullptr) {
        return 1;
    }

    char *q = realloc(p, 0);            /* BROKEN - do not copy */

    printf("%s\n", q == nullptr ? "a null pointer" : "an address");
    return 0;
}
