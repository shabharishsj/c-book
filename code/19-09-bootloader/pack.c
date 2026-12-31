/* On the PC: puts a header in front of a program. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"

int main(int argc, char *argv[])
{
    static unsigned char image[IMAGE_MOST + 1];
    struct header h = {.magic = IMAGE_MAGIC};
    FILE *file = NULL;
    size_t total = 0;

    if (argc != 4) {
        fprintf(stderr, "Usage: pack PROGRAM.bin IMAGE VERSION\n");
        return 2;
    }
    file = fopen(argv[1], "rb");
    if (file == NULL) {
        perror(argv[1]);
        return 1;
    }
    memset(image, 0xFF, HEADER_SIZE);                   /* like erased flash */
    h.size = (uint32_t)fread(image + HEADER_SIZE, 1, sizeof image - HEADER_SIZE, file);
    fclose(file);
    total = HEADER_SIZE + h.size;
    if (total > IMAGE_MOST) {
        fprintf(stderr, "%s is too large\n", argv[1]);
        return 1;
    }
    h.version = (uint32_t)strtoul(argv[3], NULL, 10);
    h.crc = crc32(image + HEADER_SIZE, h.size);
    memcpy(image, &h, sizeof h);                        /* PC and chip: both little-endian */
    file = fopen(argv[2], "wb");
    if (file == NULL || fwrite(image, 1, total, file) != total || fclose(file) != 0) {
        perror(argv[2]);
        return 1;
    }
    printf("%s: version %u, %u bytes, crc %08x\n", argv[2], (unsigned int)h.version,
           (unsigned int)h.size, (unsigned int)h.crc);
    return 0;
}
