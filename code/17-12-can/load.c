#include <stdio.h>

int main(void)
{
    const struct {
        const char *name;
        int bytes;
        int every_ms;
    } messages[] = {
        {"brake", 8, 10}, {"engine", 8, 10}, {"steering", 6, 10}, {"doors", 2, 100},
        {"radio", 8, 50}
    };
    const double bits_per_second = 125000;
    double total = 0;

    for (int i = 0; i < 5; i++) {
        int bits = 47 + 8 * messages[i].bytes + (34 + 8 * messages[i].bytes - 1) / 4;
        double load = bits * (1000.0 / messages[i].every_ms) / bits_per_second * 100;

        printf("%-9s %3d bits, %5.1f %%\n", messages[i].name, bits, load);
        total += load;
    }
    printf("all together %.1f %%\n", total);
    return 0;
}
