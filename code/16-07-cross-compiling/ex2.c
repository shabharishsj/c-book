#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void describe(const uint8_t h[20])
{
    if (memcmp(h, "\x7F" "ELF", 4) != 0) {
        printf("not an ELF file\n");
        return;
    }

    int processor = h[5] == 1 ? h[18] | h[19] << 8 : h[18] << 8 | h[19];

    printf("%d bits, %s, ", h[4] == 1 ? 32 : 64, h[5] == 1 ? "little" : "big");
    switch (processor) {
    case 40:
        printf("ARM\n");
        break;
    case 62:
        printf("x86-64\n");
        break;
    case 183:
        printf("ARM 64\n");
        break;
    default:
        printf("processor %d\n", processor);
    }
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
