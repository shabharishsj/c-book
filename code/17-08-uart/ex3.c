#include <stdio.h>

/* A frame of 10 bits. */
static int decode(const char *bits)
{
    int c = 0;

    if (bits[0] != '0' || bits[9] != '1') {
        return -1;
    }
    for (int i = 0; i < 8; i++) {
        c |= (bits[1 + i] - '0') << i;
    }
    return c;
}

int main(void)
{
    const char *const frames[] = {
        "0000100101", "0101001101", "0001101101", "0001101101", "0111101101", "0100000000"
    };

    for (int i = 0; i < 6; i++) {
        int c = decode(frames[i]);

        if (c == -1) {
            printf(" framing error");
        } else {
            printf("%c", c);
        }
    }
    printf("\n");
    return 0;
}
