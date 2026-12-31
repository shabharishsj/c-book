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

static bool place(struct memory *ram, struct memory *flash, uint32_t size, struct placed *p)
{
    /* TODO */
    (void)ram;
    (void)flash;
    (void)size;
    (void)p;
    return false;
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
