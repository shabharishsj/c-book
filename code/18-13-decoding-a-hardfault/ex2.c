#include <stdint.h>
#include <stdio.h>

static void explain(const uint32_t frame[8])
{
    unsigned int handler = frame[7] & 0x1FF;

    printf("pc %x, caller %x, ", (unsigned)frame[6], (unsigned)(frame[5] & ~1u));
    if (handler == 0) {
        printf("main\n");
    } else {
        printf("handler %u\n", handler);
    }
}

int main(void)
{
    const uint32_t a[8] = {0x20000010, 1, 2, 3, 0, 0x000001EF, 0x000001BA, 0x61000000};
    const uint32_t b[8] = {0, 0, 0, 0, 0, 0xFFFFFFF9, 0x00000310, 0x2100000F};

    explain(a);
    explain(b);
    return 0;
}
