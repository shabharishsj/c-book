#include <stdbit.h>
#include <stdint.h>
#include <stdio.h>

static void report(uint8_t lamps)
{
    unsigned int on = 0;        /* how many lamps are on? */
    unsigned int off = 0;       /* how many are off? */
    unsigned int first = 0;     /* the lowest bit that is 1, counted from 0 */
    bool alone = false;         /* is exactly one lamp on? */

    printf("%u on, %u off", on, off);
    if (on > 0) {
        printf(", first %u", first);
    }
    printf("%s\n", alone ? ", alone" : "");
}

int main(void)
{
    report(0b0110'0100);
    report(0b0001'0000);
    report(0);
    return 0;
}
