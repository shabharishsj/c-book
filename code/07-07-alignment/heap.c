#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    float *samples = aligned_alloc(64, 256 * sizeof *samples);

    if (samples == NULL) {
        return 1;
    }
    printf("divisible by 64: %d\n", (uintptr_t)samples % 64 == 0);
    free(samples);
    return 0;
}
