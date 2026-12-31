#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t now = 0;
    uint32_t last = 0;
    uint32_t step = 0;
    int count = 0;

    while (now < 1200) {
        step = (step * 7 + 3) % 31;             /* rounds of 0 to 30 ms */
        now += step;
        if (now - last >= 100) {
            last += 100;
            count++;
            printf("%d: %u\n", count, (unsigned)(now / 100));
        }
    }
    return 0;
}
