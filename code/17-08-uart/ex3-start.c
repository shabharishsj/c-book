#include <stdio.h>

/* A frame of 10 bits. */
static int decode(const char *bits)
{
    int c = 0;

    for (int i = 1; i <= 8; i++) {
        c = c * 2 + (bits[i] - '0');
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
