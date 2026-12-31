#include <stdint.h>
#include <stdio.h>

int main(void)
{
    int32_t coarse = 0;                         /* whole numbers: BROKEN */
    int32_t fine = 0;                           /* the same in Q24.8 */

    for (int i = 0; i < 1000; i++) {
        coarse += (100 - coarse) / 16;
        fine += (100 * 256 - fine) / 16;
    }
    printf("whole numbers: %d\n", (int)coarse);
    printf("with 8 bits behind the point: %.2f\n", fine / 256.0);
    return 0;
}
