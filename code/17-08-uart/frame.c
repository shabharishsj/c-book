#include <stdio.h>

/* The frame of a character, as a text of 10 bits. */
static void frame(unsigned char c, char bits[11])
{
    bits[0] = '0';                              /* start */
    for (int i = 0; i < 8; i++) {
        bits[1 + i] = c >> i & 1 ? '1' : '0';   /* the lowest one first */
    }
    bits[9] = '1';                              /* stop */
    bits[10] = '\0';
}

int main(void)
{
    const char *text = "Hi";

    for (; *text != '\0'; text++) {
        char bits[11];

        frame((unsigned char)*text, bits);
        printf("%c = 0x%02X: %s\n", *text, (unsigned)*text, bits);
    }
    return 0;
}
