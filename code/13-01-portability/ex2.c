#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static bool char_is_signed(void)
{
    return CHAR_MIN < 0;
}

static bool low_byte_first(void)
{
    uint16_t number = 1;
    unsigned char bytes[sizeof number] = {0};

    memcpy(bytes, &number, sizeof number);
    return bytes[0] == 1;
}

int main(void)
{
    printf("char: %s\n", char_is_signed() ? "signed" : "unsigned");
    printf("byte order: %s byte first\n", low_byte_first() ? "low" : "high");
    printf("int %zu, long %zu, pointer %zu bytes\n", sizeof(int), sizeof(long),
           sizeof(void *));
    return 0;
}
