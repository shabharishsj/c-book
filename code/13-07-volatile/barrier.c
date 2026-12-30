#include <stdint.h>

#define COMPILER_BARRIER() __asm__ volatile ("" : : : "memory")

uint32_t place[2];
volatile int ready;

void publish(uint32_t x)
{
    place[0] = x;
    COMPILER_BARRIER();
    ready = 1;
    COMPILER_BARRIER();
    place[1] = x;
}
