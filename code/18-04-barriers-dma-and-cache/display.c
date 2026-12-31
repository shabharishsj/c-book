#include <stdio.h>
#include "cache.h"

enum { OUT = 0, IN = 64, SIZE = 4 };            /* addresses in the RAM */

static void core_puts(unsigned int address, const char *text)
{
    for (unsigned int i = 0; i < SIZE; i++) {
        core_write(address + i, (uint8_t)text[i]);
    }
}

static void show(const char *who, unsigned int address, uint8_t (*read)(unsigned int))
{
    printf("%-18s", who);
    for (unsigned int i = 0; i < SIZE; i++) {
        putchar(read(address + i));
    }
    putchar('\n');
}

static void dma_receives(unsigned int address, const char *text)
{
    for (unsigned int i = 0; i < SIZE; i++) {
        dma_write(address + i, (uint8_t)text[i]);
    }
}

int main(void)
{
    core_puts(OUT, "19.0");
    cache_clean(OUT, SIZE);
    core_puts(OUT, "21.5");
    show("the core reads", OUT, core_read);
    show("the DMA sends", OUT, dma_read);
    cache_clean(OUT, SIZE);                     /* the cure for sending */
    show("after clean", OUT, dma_read);

    core_puts(IN, "????");                      /* an old message */
    cache_clean(IN, SIZE);                      /* now the line is not dirty */
    dma_receives(IN, "7.25");
    show("the DMA wrote", IN, dma_read);
    show("the core reads", IN, core_read);
    cache_invalidate(IN, SIZE);                 /* the cure for receiving */
    show("after invalidate", IN, core_read);
    return 0;
}
