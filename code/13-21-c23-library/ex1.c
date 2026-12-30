#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint16_t total = 0;

    printf("%d ", ckd_add(&total, 200, 50));
    printf("%d\n", total);
    printf("%d ", ckd_add(&total, total, 50));
    printf("%d\n", total);
    return 0;
}
