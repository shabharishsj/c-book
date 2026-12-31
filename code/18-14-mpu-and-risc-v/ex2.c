#include <stdint.h>
#include <stdio.h>

static unsigned int size_code(uint32_t size)
{
    unsigned int halved = 0;

    if (size < 32 || (size & (size - 1)) != 0) {
        return 0;
    }
    while (size > 1) {
        size /= 2;
        halved++;
    }
    return halved - 1;
}

int main(void)
{
    const uint32_t sizes[] = {32, 1024, 65536, 16, 1000, 0, 0x80000000};

    for (size_t i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
        printf("%u ", size_code(sizes[i]));
    }
    printf("\n");
    return 0;
}
