#include <stdio.h>

enum { CLOCK = 25000000, LOOK = 10, INTERRUPT = 60, BLOCK_COST = 300, BLOCK = 64 };

struct source {
    const char *name;
    double per_second;
};

static double percent(double cycles_per_second)
{
    return cycles_per_second / CLOCK * 100;
}

int main(void)
{
    static const struct source sources[] = {
        {"button", 10}, {"serial port 115200", 11520}, {"sound 48 kHz", 48000},
        {"display over SPI", 1250000}
    };

    printf("%-20s %8s %10s %8s\n", "", "polling", "interrupt", "DMA");
    for (size_t i = 0; i < sizeof sources / sizeof sources[0]; i++) {
        double n = sources[i].per_second;

        printf("%-20s %7.2f%% %9.2f%% %7.2f%%\n", sources[i].name, percent(2 * n * LOOK),
               percent(n * INTERRUPT), percent(n / BLOCK * BLOCK_COST));
    }
    return 0;
}
