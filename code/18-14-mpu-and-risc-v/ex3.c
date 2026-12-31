#include <stdint.h>
#include <stdio.h>

struct region {
    uint32_t begin;
    uint32_t size;
};

static struct region cover(uint32_t address, uint32_t bytes)
{
    uint32_t size = 32;

    while (address / size * size + size < address + bytes) {
        size *= 2;
    }
    return (struct region){address / size * size, size};
}

static void show(uint32_t address, uint32_t bytes)
{
    struct region r = cover(address, bytes);

    printf("%x to %x: %s\n", (unsigned)r.begin, (unsigned)(r.begin + r.size),
           r.begin <= address && address + bytes <= r.begin + r.size ? "covered" : "HOLE");
}

int main(void)
{
    show(0x20000000, 100);
    show(0x20000060, 100);
    show(0x200003F0, 32);
    return 0;
}
