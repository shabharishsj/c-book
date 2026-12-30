#include <stdio.h>
#include "array.h"

int main(void)
{
    struct array a = {0};

    for (int i = 0; i < 8; i++) {
        if (!array_push(&a, i)) {
            return 1;
        }
    }

    int *first = &a.items[0];           /* BROKEN - do not copy */

    if (!array_push(&a, 8)) {
        return 1;
    }
    *first = 100;
    printf("%d\n", a.items[0]);
    array_free(&a);
    return 0;
}
