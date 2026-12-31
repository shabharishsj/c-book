#include <arpa/inet.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    unsigned char bytes[4];
    uint16_t small = htons(258);
    uint32_t large = htonl(1);

    memcpy(bytes, &small, sizeof small);
    printf("%d %d\n", bytes[0], bytes[1]);
    small = htons(80);
    memcpy(bytes, &small, sizeof small);
    printf("%d %d\n", bytes[0], bytes[1]);
    memcpy(bytes, &large, sizeof large);
    printf("%d %d %d %d\n", bytes[0], bytes[1], bytes[2], bytes[3]);
    printf("%u\n", (unsigned)ntohl(large));
    return 0;
}
