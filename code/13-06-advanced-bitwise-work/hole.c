#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint64_t board = 0xFFFFFFFFFFFFFFFF;        /* all 64 squares occupied */
    uint32_t square = 1U << 5;

    board &= ~square;                           /* free only square 5 */
    printf("%016llx\n", (unsigned long long)board);
    return 0;
}
