#include <stdio.h>

static int memory[8] = {10, 20, 30, 40, 50, 60, 70, 80};

struct watch {
    int place;
    int limit;                  /* report only values below this */
};

static const struct watch guard = {.place = 4, .limit = 0};

static void store(int place, int value, const char *writer)
{
    int old = memory[place];

    if (place == guard.place && value != old && value < guard.limit) {
        printf("memory[%d]: %d -> %d by %s\n", place, old, value, writer);
    }
    memory[place] = value;
}

int main(void)
{
    store(4, 25, "refill");
    store(3, -1, "refill");
    store(4, -5, "sell");
    store(4, -5, "sell");
    store(4, 12, "refill");
    store(4, -1, "repair");
    printf("memory[4] = %d\n", memory[4]);
    return 0;
}
