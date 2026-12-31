#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>

int main(void)
{
    size_t size = 7;
    uint32_t n = 3000000000u;

    printf("[%5d] [%-5d] [%05d] [%+d] [% d]\n", 42, 42, 42, 42, 42);
    printf("[%#x] [%.3d] [%X] [%o]\n", 42u, 42, 255u, 8u);
    printf("[%.2f] [%8.2f] [%e] [%g]\n", 3.14159, 3.14159, 1500.0, 1500.0);
    printf("[%g] [%g] [%.0f] [%.0f]\n", 0.0001, 0.00001, 2.5, 3.5);
    printf("[%.3s] [%8s] [%-8s] [%.*s]\n", "hello", "hello", "hello", 2, "hello");
    printf("[%zu] [%" PRIu32 "] [%lld] [%c] [%%]\n", size, n, -5LL, 'A');
    return 0;
}
