#include <stdint.h>
#include <stdio.h>

struct frame {
    uint32_t r0;
    uint32_t r1;
    uint32_t r2;
    uint32_t r3;
    uint32_t r12;
    uint32_t lr;
    uint32_t return_address;
    uint32_t status;
};

static void serve(struct frame *f, unsigned int number)
{
    switch (number) {
    case 1:
        f->r0 += f->r1;
        break;
    case 2:
        f->r0 = f->r0 > f->r1 ? f->r0 : f->r1;
        break;
    case 3:
        f->r0 = f->r1 <= 100 ? f->r1 : 0;
        break;
    default:
        f->r0 = 0xFFFFFFFF;                     /* no such service */
        break;
    }
}

static void call(unsigned int number, uint32_t a, uint32_t b)
{
    struct frame f = {.r0 = a, .r1 = b};

    serve(&f, number);
    printf("%u\n", (unsigned)f.r0);
}

int main(void)
{
    call(1, 20, 22);
    call(2, 7, 9);
    call(3, 1, 100);
    call(3, 1, 101);
    call(4, 1, 1);
    return 0;
}
