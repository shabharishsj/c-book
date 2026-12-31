#include <stdint.h>
#include <stdio.h>

enum { LINE = 32 };

struct range {
    uint32_t begin;
    uint32_t bytes;
};

static struct range lines_of(uint32_t address, uint32_t size)
{
    uint32_t begin = address / LINE * LINE;
    uint32_t end = (address + size + LINE - 1) / LINE * LINE;

    return (struct range){begin, end - begin};
}

static void show(uint32_t address, uint32_t size)
{
    struct range r = lines_of(address, size);

    printf("%u %u\n", (unsigned)r.begin, (unsigned)r.bytes);
}

int main(void)
{
    show(0, 32);
    show(0, 33);
    show(40, 4);
    show(60, 8);
    show(100, 100);
    printf("%d\n", LINE);
    return 0;
}
