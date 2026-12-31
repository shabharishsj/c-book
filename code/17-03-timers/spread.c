#include <stdio.h>

int main(void)
{
    const int clock = 10;                       /* beats */
    const int wished = 3;                       /* rounds in this time */
    int rest = 0;
    int total = 0;

    for (int round = 0; round < 6; round++) {
        int beats = (clock + rest) / wished;    /* the next reload + 1 */

        rest = (clock + rest) % wished;
        total += beats;
        printf("%d ", beats);
    }
    printf("= %d beats for 6 rounds\n", total);
    return 0;
}
