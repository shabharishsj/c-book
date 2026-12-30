#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t number = 258;
    const unsigned char *bytes = (const unsigned char *)&number;

    for (size_t i = 0; i < sizeof number; i++) {
        printf("%02x ", (unsigned int)bytes[i]);
    }
    printf("\n");
    return 0;
}
