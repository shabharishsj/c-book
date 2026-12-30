#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint64_t lower = 0;
    uint64_t upper = 0;
    uint64_t factor = 0;

    if (scanf("%" SCNu64 " %" SCNu64, &lower, &factor) != 2) {
        return 1;
    }
    __asm__ ("mulq %2"
             : "+a" (lower), "=d" (upper)
             : "r" (factor)
             : "cc");
    printf("upper %" PRIu64 "\n", upper);
    printf("lower %" PRIu64 "\n", lower);
    return 0;
}
