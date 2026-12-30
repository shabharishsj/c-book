#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const unsigned char file_content[4] = {0x00, 0x00, 0x03, 0xe8};
    uint32_t number = 0;

    memcpy(&number, file_content, sizeof number);       /* the same as fread */
    printf("%u\n", (unsigned int)number);
    return 0;
}
