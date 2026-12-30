#include <stdint.h>
#include <stdio.h>

static volatile uint32_t level = 5;

static uint32_t twice(uint32_t *p)
{
    return *p + *p;
}

int main(void)
{
    printf("%u\n", (unsigned int)twice(&level));
    return 0;
}
