#include <stdio.h>
#include <string.h>
#include "dma.h"

static struct dma d;
static volatile char wire;

/* Plays the stack: the next function gets the same place again. */
static char stack[32];

static char *new_room(void)
{
    memset(stack, '#', sizeof stack);
    return stack;
}

static void start_message(void)
{
    char *text = new_room();

    strcpy(text, "temperature");
    dma_start(&d, text, &wire, 11, DMA_WIDTH_1 | DMA_SOURCE_MOVES);
}

static void something_else(void)
{
    char *numbers = new_room();

    numbers[0] = '1';
}

int main(void)
{
    start_message();
    dma_request(&d);
    putchar(wire);
    something_else();
    for (int i = 0; i < 10; i++) {
        dma_request(&d);
        putchar(wire);
    }
    printf("\n");
    return 0;
}
