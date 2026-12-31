#include <stdint.h>
#include <stdio.h>

static void describe(const uint8_t h[20])
{
    /* TODO */
    (void)h;
    printf("?\n");
}

int main(void)
{
    const uint8_t chip[20] = {0x7F, 'E', 'L', 'F', 1, 1, [18] = 40, 0};
    const uint8_t pc[20] = {0x7F, 'E', 'L', 'F', 2, 1, [18] = 62, 0};
    const uint8_t big[20] = {0x7F, 'E', 'L', 'F', 1, 2, [18] = 0, 8};
    const uint8_t text[20] = "#include <stdio.h>";

    describe(chip);
    describe(pc);
    describe(big);
    describe(text);
    return 0;
}
