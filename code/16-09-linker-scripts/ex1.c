#include <stdint.h>
#include <stdio.h>

static uint32_t align(uint32_t address, uint32_t to)
{
    return (address + to - 1) / to * to;
}

int main(void)
{
    const uint32_t sizes[] = {5, 4, 1, 8};
    uint32_t dot = 0x20000000;

    for (int i = 0; i < 4; i++) {
        dot = align(dot, 4);
        printf("%c 0x%08X\n", 'a' + i, (unsigned)dot);
        dot += sizes[i];
    }
    printf("dot 0x%08X\n", (unsigned)dot);
    return 0;
}
