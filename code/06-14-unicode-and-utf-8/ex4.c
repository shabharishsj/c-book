#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

size_t encode(uint32_t code, char *to)
{
    size_t n = 0;

    if (code < 0x80U) {
        to[n++] = (char)code;
    } else if (code < 0x800U) {
        to[n++] = (char)(0xC0U | (code >> 6));
        to[n++] = (char)(0x80U | (code & 0x3FU));
    } else if (code < 0x10000U && !(code >= 0xD800U && code <= 0xDFFFU)) {
        to[n++] = (char)(0xE0U | (code >> 12));
        to[n++] = (char)(0x80U | ((code >> 6) & 0x3FU));
        to[n++] = (char)(0x80U | (code & 0x3FU));
    } else if (code >= 0x10000U && code <= 0x10FFFFU) {
        to[n++] = (char)(0xF0U | (code >> 18));
        to[n++] = (char)(0x80U | ((code >> 12) & 0x3FU));
        to[n++] = (char)(0x80U | ((code >> 6) & 0x3FU));
        to[n++] = (char)(0x80U | (code & 0x3FU));
    }
    to[n] = '\0';
    return n;
}

int main(void)
{
    char s[5] = "";
    size_t n = 0;

    n = encode(0x41U, s);
    assert(n == 1 && strcmp(s, "A") == 0);
    n = encode(0xEBU, s);
    assert(n == 2 && strcmp(s, "ë") == 0);
    n = encode(0x20ACU, s);
    assert(n == 3 && strcmp(s, "€") == 0);
    n = encode(0x1F600U, s);
    assert(n == 4 && strcmp(s, "😀") == 0);
    n = encode(0xD800U, s);
    assert(n == 0 && s[0] == '\0');
    n = encode(0x110000U, s);
    assert(n == 0);

    for (uint32_t code = 0x3B1U; code <= 0x3C9U; code++) {
        encode(code, s);
        printf("%s", s);
    }
    printf("\n");
    return 0;
}
