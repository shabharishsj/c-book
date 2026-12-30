#include <assert.h>
#include <stdio.h>

int bytes_in_character(char first)
{
    unsigned int b = (unsigned char)first;

    if (b < 0x80U) {
        return 1;
    }
    if ((b & 0xE0U) == 0xC0U) {
        return 2;
    }
    if ((b & 0xF0U) == 0xE0U) {
        return 3;
    }
    if ((b & 0xF8U) == 0xF0U) {
        return 4;
    }
    return 0;
}

int main(void)
{
    const char *text = "aë€😀";

    assert(bytes_in_character('A') == 1);
    assert(bytes_in_character('\0') == 1);
    assert(bytes_in_character(text[1]) == 2);
    assert(bytes_in_character(text[2]) == 0);
    assert(bytes_in_character(text[3]) == 3);
    assert(bytes_in_character(text[6]) == 4);
    assert(bytes_in_character('\xff') == 0);
    printf("All tests passed.\n");
    return 0;
}
