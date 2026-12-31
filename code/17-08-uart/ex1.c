#include <stdio.h>

int main(void)
{
    const char *wire = "0110000101";
    unsigned int c = 0;

    for (int i = 0; i < 8; i++) {
        c |= (unsigned)(wire[1 + i] - '0') << i;
    }
    printf("0x%02X %c\n", c, (int)c);
    return 0;
}
