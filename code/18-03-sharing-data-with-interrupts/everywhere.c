#include <stdbool.h>
#include <stdio.h>

static int seconds;
static int tenths;

static int place;                       /* the step that we are at */
static int interrupt_at;                /* here, the interrupt comes */
static bool locked;
static bool pending;

static void handler(void)
{
    tenths++;
    if (tenths == 10) {
        tenths = 0;
        seconds++;
    }
}

/* Between two steps. On the chip, this would be an empty macro. */
static void step(void)
{
    if (place == interrupt_at) {
        if (locked) {
            pending = true;             /* it waits until we unlock */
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

static int time_open(void)
{
    step();
    int s = seconds;
    step();
    int t = tenths;
    step();
    return s * 10 + t;
}

static int time_locked(void)
{
    step();
    lock();
    step();
    int s = seconds;
    step();
    int t = tenths;
    step();
    unlock();
    step();
    return s * 10 + t;
}

static void examine(const char *name, int (*function)(void), int steps)
{
    int bad = 0;

    for (interrupt_at = 0; interrupt_at < steps; interrupt_at++) {
        int result = 0;

        place = 0;
        seconds = 7;
        tenths = 9;                     /* the most dangerous moment */
        result = function();
        if (result != 79 && result != 80) {
            printf("%s: interrupt at %d gives %d\n", name, interrupt_at, result);
            bad++;
        }
    }
    printf("%s: %d of %d places are bad\n", name, bad, steps);
}

int main(void)
{
    examine("open", time_open, 3);
    examine("locked", time_locked, 5);
    return 0;
}
