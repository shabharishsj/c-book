#include <stdio.h>

enum { SIZE = 4 };

static int items[SIZE];
static int in = 0;
static int out = 0;

static void put(int value)
{
    items[in] = value;
    in = (in + 1) % SIZE;
}

int main(void)
{
    for (int i = 1; i <= 4; i++) {
        put(i * 10);
        printf("%d put in, the queue is %s\n", i, in == out ? "empty" : "not empty");
    }
    return 0;
}
