#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool is_over(uint32_t now, uint32_t start, uint32_t duration)
{
    /* TODO */
    (void)now;
    (void)start;
    (void)duration;
    return false;
}

int main(void)
{
    printf("%d\n", is_over(1299, 1000, 300));
    printf("%d\n", is_over(1300, 1000, 300));
    printf("%d\n", is_over(4294967295u, 4294967290u, 10));
    printf("%d\n", is_over(4, 4294967290u, 10));
    printf("%d\n", is_over(500, 4294967290u, 10));
    return 0;
}
