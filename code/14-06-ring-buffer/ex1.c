#include <stdio.h>

static int items[4];
static unsigned int in = 0;
static unsigned int out = 0;

static void put(int value)
{
    unsigned int next = (in + 1) % 4;

    if (next == out) {
        return;
    }
    items[in] = value;
    in = next;
}

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        put(i);
    }
    out = (out + 2) % 4;
    for (int i = 4; i <= 6; i++) {
        put(i);
    }
    printf("%d %d, count %u\n", items[0], items[out], (in + 4 - out) % 4);
    return 0;
}
