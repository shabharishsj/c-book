#include <stdbool.h>
#include "barrier.h"
#include "say.h"
#include "systick.h"

enum { SIZE = 8, NONE = 2 };

static uint32_t blocks[2][SIZE];
static volatile uint32_t full = NONE;           /* this block belongs to main */
static volatile uint32_t lost;

void systick(void);
void systick(void)
{
    static uint32_t filling;                    /* this block belongs to us */
    static uint32_t count;
    static uint32_t value;

    if (count == 0) {
        blocks[filling][count] = value;
        value += 100;
    } else {
        blocks[filling][count] = 1;
    }
    count++;
    if (count < SIZE) {
        return;
    }
    count = 0;
    if (full != NONE) {
        lost++;                                 /* main has not finished yet */
        return;                                 /* fill the same one again */
    }
    barrier_order();                            /* first the data, then the news */
    full = filling;
    filling = 1 - filling;
}

int main(void)
{
    systick_start(1000);
    for (int i = 0; i < 4; i++) {
        uint32_t sum = 0;

        while (full == NONE) {
            __asm__ volatile ("wfi");
        }
        barrier_order();                        /* first the news, then the data */
        for (int k = 0; k < SIZE; k++) {
            sum += blocks[full][k];
        }
        barrier_order();                        /* finished reading, then give back */
        full = NONE;
        say_number("sum of the block:", sum);
    }
    say_number("lost blocks:", lost);
    return 0;
}
