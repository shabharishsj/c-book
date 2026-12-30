#include "checksum.h"

uint8_t checksum(const uint8_t *bytes, size_t count)
{
    unsigned sum = 0;

    for (size_t i = 0; i < count; i++) {
        sum += bytes[i];
    }
    return (uint8_t)(sum & 0xFFu);
}
