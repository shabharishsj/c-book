#include <stdio.h>

#include "checksum.h"

int main(void)
{
    static const uint8_t message[] = {0x48, 0x65, 0x6C, 0x6C, 0x6F};

    printf("checksum 0x%02X\n", (unsigned)checksum(message, sizeof message));
    return 0;
}
