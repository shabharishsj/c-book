#include <stdint.h>
#include <stdio.h>

int main(void)
{
    size_t count = SIZE_MAX / 4 + 2;
    size_t bytes = count * sizeof(int);

    printf("%zu elements\n", count);
    printf("%zu bytes\n", bytes);
    return 0;
}
