#include <stdint.h>
#include <stdio.h>

static uint32_t flash[8] = {0xAA, 0xBB, 10, 20, 30, 0xCC, 0xDD, 0xEE};
static uint32_t ram[8] = {9, 9, 9, 9, 9, 9, 9, 9};

static void reset(const uint32_t *data_source, uint32_t *data_begin, uint32_t *data_end,
                  uint32_t *bss_begin, uint32_t *bss_end)
{
    /* TODO */
    (void)data_source;
    (void)data_begin;
    (void)data_end;
    (void)bss_begin;
    (void)bss_end;
}

int main(void)
{
    /* .data: 3 words from place 1 on. .bss: 2 words behind it. */
    reset(&flash[2], &ram[1], &ram[4], &ram[4], &ram[6]);
    for (int i = 0; i < 8; i++) {
        printf("%u ", (unsigned)ram[i]);
    }
    printf("\n");
    reset(&flash[0], &ram[0], &ram[0], &ram[7], &ram[7]);       /* both empty */
    printf("%u %u\n", (unsigned)ram[0], (unsigned)ram[7]);
    return 0;
}
