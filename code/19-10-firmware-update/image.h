#ifndef IMAGE_H
#define IMAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    PLACES = 2,                                 /* A and B */
    PLACE_SIZE = 0xC000,                        /* 48 KB each, with the header */
    HEADER_SIZE = 0x100,
    PRODUCT = 6000                              /* our device. Other devices, other number */
};

#define IMAGE_MAGIC 0x31474D49u                 /* "IMG1" */

struct header {
    uint32_t magic;
    uint32_t product;                           /* for which device is it? */
    uint32_t version;
    uint32_t size;                              /* of the program, without header */
    uint32_t crc;                               /* CRC-32 of the program */
};

uint32_t crc32(const void *data, size_t size);
bool image_is_good(const void *image);

#endif
