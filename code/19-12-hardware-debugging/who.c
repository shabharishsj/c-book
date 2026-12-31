#include "say.h"

enum { MOST = 4 };

/* The linker puts them one after the other, in this order. */
__attribute__((section(".data.1"))) static volatile uint32_t samples[MOST] = {1};
__attribute__((section(".data.2"))) static volatile uint32_t limit = 80;

/* BROKEN - do not copy: nobody checks where the array ends. */
__attribute__((noinline)) static void store(uint32_t value)
{
    static uint32_t place;

    samples[place] = value;
    place++;
}

static void measure(void)
{
    for (uint32_t i = 0; i < 5; i++) {
        store(20 + i);
    }
}

int main(void)
{
    say_number("limit", limit);
    measure();
    say_number("limit", limit);
    return 0;
}
