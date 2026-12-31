#include <stdbool.h>
#include <stdio.h>

enum { SIZE = 4 };

static int ring[SIZE];
static unsigned int in;
static unsigned int out;
static unsigned int lost;

static bool event_put(int value)
{
    /* TODO */
    (void)value;
    return false;
}

static bool event_get(int *value)
{
    /* TODO */
    (void)value;
    return false;
}

int main(void)
{
    int value = 0;

    for (int i = 1; i <= 6; i++) {
        event_put(i * 10);
    }
    if (event_get(&value)) {
        printf("%d\n", value);
    }
    event_put(70);
    while (event_get(&value)) {
        printf("%d\n", value);
    }
    printf("lost %u, %u %u\n", lost, in, out);
    (void)ring;
    return 0;
}
