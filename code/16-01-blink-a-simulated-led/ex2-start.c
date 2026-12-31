#include "board.h"

static void beat(void)
{
    /* TODO: LED 0 on for 100 ms, without changing LED 1 */
    wait_ms(100);
}

int main(void)
{
    for (;;) {
        beat();
        wait_ms(100);
        beat();
        wait_ms(700);
    }
}
