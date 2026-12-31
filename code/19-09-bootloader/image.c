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

enum image_state image_check(const void *image)
{
    const struct header *h = image;

    if (h->magic != IMAGE_MAGIC) {
        return IMAGE_NONE;
    }
    if (h->size < 8 || h->size > IMAGE_MOST - HEADER_SIZE) {
        return IMAGE_SIZE;                      /* check this before the CRC */
    }
    if (crc32((const unsigned char *)image + HEADER_SIZE, h->size) != h->crc) {
        return IMAGE_DAMAGED;
    }
    return IMAGE_GOOD;
}
