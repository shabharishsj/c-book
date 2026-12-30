#include <stdint.h>
#include <stdio.h>

/* How many ways are there for the remaining rows? */
static long count(uint32_t full, uint32_t columns, uint32_t left, uint32_t right)
{
    long ways = 0;

    if (columns == full) {
        return 1;                               /* a queen in each column */
    }
    for (uint32_t available = ~(columns | left | right) & full; available != 0;
         available &= available - 1) {
        uint32_t place = available & (0U - available);

        ways += count(full, columns | place, (left | place) << 1,
                      (right | place) >> 1);
    }
    return ways;
}

int main(void)
{
    int n = 0;

    if (scanf("%d", &n) != 1 || n < 1 || n > 13) {
        printf("1 to 13, please\n");
        return 1;
    }
    printf("%ld\n", count((UINT32_C(1) << n) - 1, 0, 0, 0));
    return 0;
}
