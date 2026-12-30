#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

static uint64_t read_counter(void)
{
    uint32_t low;
    uint32_t high;

    __asm__ volatile ("rdtsc" : "=a" (low), "=d" (high));
    return (uint64_t)high << 32 | low;
}

int main(void)
{
    volatile int work = 0;
    uint64_t start = read_counter();

    for (int i = 0; i < 1000; i++) {
        work = i;
    }

    uint64_t end = read_counter();

    printf("%" PRIu64 " steps\n", end - start);
    return work != 999;
}
