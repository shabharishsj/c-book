#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    alignas(64) unsigned char buffer[100] = {0};

    printf("char %zu, int %zu, double %zu\n", alignof(char), alignof(int), alignof(double));
    printf("largest normal one: %zu\n", alignof(max_align_t));
    printf("buffer divisible by 64: %d\n", (uintptr_t)buffer % 64 == 0);
    return 0;
}
