#include <stdint.h>
#include <stdio.h>

static uint8_t id;

static uint8_t next_id(void)
{
    id++;               /* simplified */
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
