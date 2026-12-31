#include "image.h"

uint32_t crc32(const void *data, size_t size)
{
    const unsigned char *p = data;
    uint32_t crc = 0xFFFFFFFF;

    for (size_t i = 0; i < size; i++) {
        crc ^= p[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320 : 0);
        }
    }
    return ~crc;
}

bool image_is_good(const void *image)
{
    const struct header *h = image;

    return h->magic == IMAGE_MAGIC && h->product == PRODUCT && h->size >= 8
           && h->size <= PLACE_SIZE - HEADER_SIZE
           && crc32((const unsigned char *)image + HEADER_SIZE, h->size) == h->crc;
}
