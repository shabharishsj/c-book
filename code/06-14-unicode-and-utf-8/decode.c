#include <stdint.h>
#include <stdio.h>

/* Reads one character at *position and moves behind it.
   Hands back its code point, or U+FFFD for bytes that are not valid. */
uint32_t next_code_point(const char **position)
{
    const unsigned char *p = (const unsigned char *)*position;
    uint32_t code = 0xFFFDU;
    int more = 0;
    uint32_t smallest = 0;

    if (p[0] < 0x80U) {
        code = p[0];
    } else if ((p[0] & 0xE0U) == 0xC0U) {
        code = p[0] & 0x1FU;
        more = 1;
        smallest = 0x80U;
    } else if ((p[0] & 0xF0U) == 0xE0U) {
        code = p[0] & 0x0FU;
        more = 2;
        smallest = 0x800U;
    } else if ((p[0] & 0xF8U) == 0xF0U) {
        code = p[0] & 0x07U;
        more = 3;
        smallest = 0x10000U;
    }
    *position += 1;

    for (int i = 1; i <= more; i++) {
        if ((p[i] & 0xC0U) != 0x80U) {
            return 0xFFFDU;    /* cut off in the middle */
        }
        code = (code << 6) | (p[i] & 0x3FU);
        *position += 1;
    }
    if (code < smallest || code > 0x10FFFFU || (code >= 0xD800U && code <= 0xDFFFU)) {
        return 0xFFFDU;
    }
    return code;
}

int main(void)
{
    const char *text = "Zoë €😀";

    while (*text != '\0') {
        printf("U+%04X ", (unsigned int)next_code_point(&text));
    }
    printf("\n");

    text = "a\xC3" "b";
    while (*text != '\0') {
        printf("U+%04X ", (unsigned int)next_code_point(&text));
    }
    printf("\n");
    return 0;
}
