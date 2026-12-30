#include <assert.h>
#include <stdio.h>
#include "bytes.h"

int main(void)
{
    uint8_t buffer[6] = {0};

    put_u32(buffer, 1000);
    put_u16(buffer + 4, 0xABCD);
    for (int i = 0; i < 6; i++) {
        printf("%02x ", buffer[i]);
    }
    printf("\n");
    assert(get_u32(buffer) == 1000);
    assert(get_u16(buffer + 4) == 0xABCD);
    return 0;
}
