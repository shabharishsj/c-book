#include <stdio.h>
#include <stdlib.h>
#include "board.h"

/* The board on the PC. One character stands for 100 ms. */
enum { STEP = 100, STEPS = 30, LED_COUNT = 2 };

volatile uint32_t simulated_leds;

static void print_and_end(char picture[LED_COUNT][STEPS + 1])
{
    for (int led = 0; led < LED_COUNT; led++) {
        printf("LED %d  %s\n", led, picture[led]);
    }
    exit(0);
}

void wait_ms(int ms)
{
    static char picture[LED_COUNT][STEPS + 1];
    static int now = 0;                         /* simulated time in ms */

    for (int i = 0; i < ms; i++) {
        if (now % STEP == 0) {
            for (int led = 0; led < LED_COUNT; led++) {
                picture[led][now / STEP] = simulated_leds >> led & 1u ? '#' : '.';
            }
        }
        now++;
        if (now == STEP * STEPS) {
            print_and_end(picture);
        }
    }
}
