#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

struct memory {
    uint32_t begin;
    uint32_t length;
    uint32_t dot;                       /* the next free address */
};

struct placed {
    uint32_t vma;
    uint32_t lma;
};

static uint32_t align4(uint32_t address)
{
    return (address + 3) & ~3u;
}

static bool fits(const struct memory *m, uint32_t address, uint32_t size)
{
    return address - m->begin + size <= m->length;
}

static bool place(struct memory *ram, struct memory *flash, uint32_t size, struct placed *p)
{
    uint32_t vma = align4(ram->dot);
    uint32_t lma = align4(flash->dot);

    if (!fits(ram, vma, size) || !fits(flash, lma, size)) {
        return false;
    }
    p->vma = vma;
    p->lma = lma;
    ram->dot = vma + size;
    flash->dot = lma + size;
    return true;
}

int main(void)
{
    struct memory flash = {0, 1024, 501};               /* 501 bytes of code */
    struct memory ram = {0x20000000, 64, 0x20000000};
    const uint32_t sizes[] = {10, 40, 16, 8};

    for (int i = 0; i < 4; i++) {
        struct placed p = {0};

        if (place(&ram, &flash, sizes[i], &p)) {
            printf("%u bytes: vma 0x%08X, lma 0x%08X\n", (unsigned)sizes[i],
                   (unsigned)p.vma, (unsigned)p.lma);
        } else {
            printf("%u bytes: does not fit\n", (unsigned)sizes[i]);
        }
    }
    return 0;
}
