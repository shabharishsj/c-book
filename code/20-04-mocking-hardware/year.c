#include <stdio.h>

#include "fridge.h"
#include "outside-fake.h"

int main(void)
{
    struct fridge f = {0};

    outside_reset();
    for (int minute = 0; minute < 365 * 24 * 60; minute++) {
        int hour = minute / 60;

        outside.tenths = 50;                        /* 5.0 degrees */
        if (hour == 2000) {
            outside.tenths = 95;                    /* the door was open for an hour */
        }
        if (minute >= 300000 && minute < 300005) {
            outside.tenths = 120;                   /* only five minutes */
        }
        outside.now_s = (uint32_t)minute * 60;
        fridge_tick(&f);
    }
    printf("measured %d times\n", outside.reads);
    printf("messages: %d, the last one: \"%s\"\n", outside.messages, outside.last_message);
    return 0;
}
