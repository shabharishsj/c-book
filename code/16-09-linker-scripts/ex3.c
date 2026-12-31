#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const uint32_t flash[4] = {11, 22, 33, 44};
static uint32_t ram[4];

/* As from the script: places, and no values. */
static const uint32_t *const data_source = flash;
static uint32_t *const data_begin = ram;
static uint32_t *const data_end = ram + 4;

static size_t data_size(void)
{
    return (size_t)(data_end - data_begin) * sizeof *data_begin;
}

int main(void)
{
    printf("%zu bytes\n", data_size());
    memcpy(data_begin, data_source, data_size());
    for (int i = 0; i < 4; i++) {
        printf("%u ", (unsigned)ram[i]);
    }
    printf("\n");
    return 0;
}
