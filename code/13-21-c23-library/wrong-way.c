#include <stdckdint.h>
#include <stdio.h>

int main(void)
{
    int total = 0;

    /* BROKEN - do not copy */
    if (ckd_add(&total, 40, 2)) {
        printf("total %d\n", total);
    } else {
        printf("too large\n");
    }
    return 0;
}
