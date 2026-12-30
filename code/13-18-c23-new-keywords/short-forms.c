#include <stdint.h>
#include <stdio.h>

struct message {
    uint8_t kind;
    uint8_t length;
    uint16_t value;
};

static_assert(sizeof(struct message) == 4);
static_assert(sizeof(int) >= 4, "this program calculates with 32 bits");

static thread_local int errors = 0;

int main(void)
{
    alignas(16) unsigned char buffer[20] = {};

    printf("%zu\n", alignof(uint16_t));
    printf("%d\n", (int)((uintptr_t)buffer % 16));
    printf("%d %d\n", errors, buffer[19]);
    return 0;
}
