#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t size = 1;
    uint64_t chunk_size = 0x1ffffffff;      /* from the file */

    if (UINT32_MAX - chunk_size <= size) {
        printf("refused\n");
        return 1;
    }

    uint32_t total = (uint32_t)(size + chunk_size);

    printf("accepted, total %" PRIu32 "\n", total);
    return 0;
}
