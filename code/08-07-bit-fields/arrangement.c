#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct parts {
    unsigned int a : 4;
    unsigned int b : 4;
    unsigned int c : 8;
};

int main(void)
{
    struct parts p = {.a = 0x1, .b = 0x2, .c = 0x34};
    uint8_t bytes[sizeof p];

    memcpy(bytes, &p, sizeof p);
    printf("%02x %02x\n", bytes[0], bytes[1]);
    return 0;
}
