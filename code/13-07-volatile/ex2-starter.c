#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool wait_for(void *status, uint32_t mask, int tries)
{
    /* your code here */
    return false;
}

static void read_block(void *data, uint32_t *out, int count)
{
    /* your code here */
}

int main(void)
{
    static volatile uint32_t status = 0x6;
    static volatile uint32_t data = 42;
    uint32_t block[3] = {0};

    printf("%d\n", wait_for(&status, 0x2, 10));
    printf("%d\n", wait_for(&status, 0x6, 10));
    printf("%d\n", wait_for(&status, 0x9, 10));
    read_block(&data, block, 3);
    printf("%u %u %u\n", (unsigned int)block[0], (unsigned int)block[1],
           (unsigned int)block[2]);
    return 0;
}
