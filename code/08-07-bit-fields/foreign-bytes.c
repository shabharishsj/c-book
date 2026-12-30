#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* The documentation: "The upper four bits are the version, the lower four the length." */
struct header {
    uint8_t version : 4;
    uint8_t length : 4;
};

int main(void)
{
    const uint8_t received = 0x45;
    struct header h = {0};

    memcpy(&h, &received, sizeof h);
    printf("version %d, length %d\n", h.version, h.length);
    return 0;
}
