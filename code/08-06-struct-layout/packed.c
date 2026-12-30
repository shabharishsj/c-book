#include <stdint.h>
#include <stdio.h>

struct normal {
    uint8_t kind;
    uint32_t length;
};

struct __attribute__((packed)) packed {
    uint8_t kind;
    uint32_t length;
};

int main(void)
{
    struct packed p = {.kind = 1, .length = 1000};

    printf("%zu %zu\n", sizeof(struct normal), sizeof(struct packed));
    p.length++;
    printf("%u\n", (unsigned int)p.length);
    return 0;
}
