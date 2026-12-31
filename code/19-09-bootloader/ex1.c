#include <stdio.h>

int main(void)
{
    const unsigned int interrupts[] = {8, 16, 32, 48, 60, 112};

    for (int i = 0; i < 6; i++) {
        unsigned int size = (16 + interrupts[i]) * 4;
        unsigned int align = 128;

        while (align < size) {
            align *= 2;
        }
        printf("%u interrupts: %u bytes, divisible by 0x%x, 0x4100 %s\n", interrupts[i], size,
               align, 0x4100 % align == 0 ? "fits" : "does not fit");
    }
    return 0;
}
