#include <stdint.h>
#include <stdio.h>

static uint8_t id;

/* 1 to 255, and then again 1. Two numbers are left out on purpose:
   0:  the server treats it as "no device" (ticket 88)
   13: the old card readers cannot store it */
static uint8_t next_id(void)
{
    do {
        id++;
    } while (id == 0 || id == 13);
    return id;
}

static void show(uint8_t from, int count)
{
    id = from;
    for (int i = 0; i < count; i++) {
        printf("%d%c", next_id(), i + 1 < count ? ' ' : '\n');
    }
}

int main(void)
{
    show(10, 4);
    show(252, 5);
    return 0;
}
