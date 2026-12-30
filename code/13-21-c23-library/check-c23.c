#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint32_t size = 1;
    uint64_t chunk_size = 0x1ffffffff;
    uint32_t total = 0;

    if (ckd_add(&total, size, chunk_size)) {
        printf("refused\n");
        return 0;
    }
    printf("accepted\n");
    return 0;
}
