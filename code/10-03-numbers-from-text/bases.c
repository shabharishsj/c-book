#include <stdio.h>
#include <stdlib.h>

struct sample {
    const char *text;
    int base;
};

int main(void)
{
    const struct sample samples[] = {
        {"1010", 2}, {"ff", 16}, {"0xFF", 16}, {"fog", 16}, {"z", 36},
        {"77", 0}, {"0x77", 0}, {"077", 0}
    };

    for (size_t i = 0; i < sizeof samples / sizeof samples[0]; i++) {
        char *end = NULL;
        long n = strtol(samples[i].text, &end, samples[i].base);

        printf("%-5s base %2d: %4ld  left over [%s]\n",
               samples[i].text, samples[i].base, n, end);
    }
    return 0;
}
