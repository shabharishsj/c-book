#include <stdbool.h>
#include <stdio.h>

enum { NODES = 3, ID_BITS = 11 };

int main(void)
{
    const unsigned int ids[NODES] = {0x123, 0x120, 0x345};
    bool speaking[NODES] = {true, true, true};

    for (int bit = ID_BITS - 1; bit >= 0; bit--) {
        unsigned int wire = 1;                          /* recessive */

        for (int n = 0; n < NODES; n++) {
            if (speaking[n]) {
                wire &= ids[n] >> bit & 1;              /* a 0 wins */
            }
        }
        printf("bit %2d: wire %u", bit, wire);
        for (int n = 0; n < NODES; n++) {
            if (speaking[n] && (ids[n] >> bit & 1) != wire) {
                speaking[n] = false;                    /* sent 1, saw 0 */
                printf(", %03X gives up", ids[n]);
            }
        }
        printf("\n");
    }
    for (int n = 0; n < NODES; n++) {
        if (speaking[n]) {
            printf("%03X goes on\n", ids[n]);
        }
    }
    return 0;
}
