#include <stdint.h>
#include <stdio.h>

static uint8_t checksum(const uint8_t *bytes, int count)
{
    unsigned int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += bytes[i];
    }
    return (uint8_t)(0u - sum);
}

int main(void)
{
    const uint8_t data[] = {0x04, 0x01, 0xD8, 0x00, 0x2A, 0, 0, 0};
    const uint8_t upper[] = {0x02, 0x00, 0x00, 0x04, 0x08, 0x00};
    const uint8_t end[] = {0x00, 0x00, 0x00, 0x01};
    const uint8_t zero[] = {0x80, 0x80};

    printf("%02X\n", (unsigned)checksum(data, 8));
    printf("%02X\n", (unsigned)checksum(upper, 6));
    printf("%02X\n", (unsigned)checksum(end, 4));
    printf("%02X\n", (unsigned)checksum(zero, 2));
    return 0;
}
