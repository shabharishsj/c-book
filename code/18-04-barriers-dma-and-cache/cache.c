#include <stdbool.h>
#include <string.h>
#include "cache.h"

struct line {
    bool valid;
    bool dirty;                                 /* newer than the RAM */
    uint8_t data[LINE];
};

static uint8_t ram[RAM_SIZE];
static struct line lines[RAM_SIZE / LINE];      /* large enough for everything */

static struct line *load(unsigned int address)
{
    struct line *l = &lines[address / LINE];

    if (!l->valid) {
        memcpy(l->data, ram + address / LINE * LINE, LINE);
        l->valid = true;
        l->dirty = false;
    }
    return l;
}

uint8_t core_read(unsigned int address)
{
    return load(address)->data[address % LINE];
}

void core_write(unsigned int address, uint8_t value)
{
    struct line *l = load(address);

    l->data[address % LINE] = value;
    l->dirty = true;                            /* the RAM does not know yet */
}

uint8_t dma_read(unsigned int address)
{
    return ram[address];
}

void dma_write(unsigned int address, uint8_t value)
{
    ram[address] = value;                       /* the cache does not notice */
}

void cache_clean(unsigned int address, unsigned int size)
{
    for (unsigned int i = address / LINE; i <= (address + size - 1) / LINE; i++) {
        if (lines[i].valid && lines[i].dirty) {
            memcpy(ram + i * LINE, lines[i].data, LINE);
            lines[i].dirty = false;
        }
    }
}

void cache_invalidate(unsigned int address, unsigned int size)
{
    for (unsigned int i = address / LINE; i <= (address + size - 1) / LINE; i++) {
        lines[i].valid = false;
    }
}
