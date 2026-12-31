#include <stdint.h>
#include <stdio.h>

static unsigned int size_code(uint32_t size)
{
    /* TODO */
    return size;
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
