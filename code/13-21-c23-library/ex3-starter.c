#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>

static void show_size(uint32_t width, uint32_t height)
{
    uint32_t bytes = 0;

    if (ckd_add(&bytes, width * height * 4, 54)) {
        printf("too large\n");
    } else {
        printf("%u bytes\n", bytes);
    }
}

int main(void)
{
    show_size(100, 50);
    show_size(65536, 16384);
    show_size(40000, 40000);
    return 0;
}
