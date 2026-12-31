#include <stdint.h>
#include <stdio.h>

static void examine(uint32_t address)
{
    char text[5] = "";
    int printable = 1;

    for (int i = 0; i < 4; i++) {
        text[i] = (char)(address >> 8 * i);
        printable = printable && text[i] >= ' ' && text[i] <= '~';
    }
    if (printable) {
        printf("%08x is the text \"%s\"\n", (unsigned)address, text);
    } else {
        printf("%08x is no text\n", (unsigned)address);
    }
}

int main(void)
{
    examine(0x706D616C);
    examine(0x20005000);
    examine(0x00000004);
    examine(0x2164614C);
    return 0;
}
