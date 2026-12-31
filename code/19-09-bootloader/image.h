#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>
#include <stdint.h>

/* The memory of our device. Both programs and the tool on the PC use this. */
enum {
    IMAGE_PLACE = 0x4000,                       /* the header begins here */
    HEADER_SIZE = 0x100,                        /* behind it, the program */
    IMAGE_MOST = 0xC000                         /* largest header + program: 48 KB */
};

#define IMAGE_MAGIC 0x31474D49u                 /* "IMG1" */

struct header {
    uint32_t magic;
    uint32_t version;
    uint32_t size;                              /* of the program, without header */
    uint32_t crc;                               /* CRC-32 of the program */
};

enum image_state { IMAGE_GOOD, IMAGE_NONE, IMAGE_SIZE, IMAGE_DAMAGED };

uint32_t crc32(const void *data, size_t size);

/* image: the header, with the program HEADER_SIZE bytes behind it. */
enum image_state image_check(const void *image);

#endif
