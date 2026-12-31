#include <stdbool.h>
#include <stdio.h>

static int bars;
static int sold;
static int place;
static int interrupt_at;
static bool locked;
static bool pending;

static void handler(void)
{
    if (bars > 0) {
        bars--;
        sold++;
    }
}

static void step(void)
{
    if (place == interrupt_at) {
        if (locked) {
            pending = true;
        } else {
            handler();
        }
    }
    place++;
}

static void lock(void)
{
    locked = true;
}

static void unlock(void)
{
    locked = false;
    if (pending) {
        pending = false;
        handler();
    }
}

static void sell(void)
{
    step();
    if (bars > 0) {
        step();
        bars--;
        step();
        sold++;
    }
    step();
}

int main(void)
{
    int bad = 0;

    lock();                             /* only so that both are used */
    unlock();
    for (interrupt_at = 0; interrupt_at < 4; interrupt_at++) {
        place = 0;
        bars = 1;
        sold = 0;
        sell();
        printf("interrupt at %d: %d left, %d sold\n", interrupt_at, bars, sold);
        bad += bars != 0 || sold != 1;
    }
    printf("%d bad\n", bad);
    return 0;
}
