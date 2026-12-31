#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct image {
    char program[32];
    uint32_t crc;
};

static uint32_t crc32(const void *data, size_t size)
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

/* The device. */
static void install(const struct image *image)
{
    bool good = image->crc == crc32(image->program, sizeof image->program);

    printf("%s: %s\n", image->program, good ? "installed" : "refused");
}

int main(void)
{
    struct image image = {.program = "open only with the right code"};

    image.crc = crc32(image.program, sizeof image.program);     /* the maker */
    install(&image);
    strcpy(image.program, "open for everybody");                /* the attacker */
    install(&image);
    image.crc = crc32(image.program, sizeof image.program);     /* knows CRC-32, too */
    install(&image);
    return 0;
}
