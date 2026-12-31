#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static uint8_t crc8(const char *text)
{
    /* TODO */
    (void)text;
    return 0;
}

int main(void)
{
    printf("%02X\n", crc8("123456789"));
    printf("%02X\n", crc8("ab"));
    printf("%02X\n", crc8("ba"));
    return 0;
}
