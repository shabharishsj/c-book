#include <stdbool.h>
#include <stdio.h>

/* A slave with mode 0: the first bit is there from the beginning. At each
   falling edge, the next one follows. */
struct slave {
    unsigned int bits;
    bool sck;
};

static void set_clock(struct slave *s, bool sck)
{
    if (s->sck && !sck) {
        s->bits = s->bits << 1 & 0xFF;
    }
    s->sck = sck;
}

static unsigned int read_byte(struct slave *s, int mode)
{
    bool quiet = mode >= 2;
    bool second = mode % 2 == 1;
    unsigned int result = 0;

    set_clock(s, quiet);
    s->bits = 0x9A;                             /* CS falls: a new answer */
    for (int i = 0; i < 8; i++) {
        set_clock(s, !quiet);                   /* the first edge */
        if (!second) {
            result = result << 1 | (s->bits >> 7 & 1);
        }
        set_clock(s, quiet);                    /* the second edge */
        if (second) {
            result = result << 1 | (s->bits >> 7 & 1);
        }
    }
    return result;
}

int main(void)
{
    for (int mode = 0; mode < 4; mode++) {
        struct slave s = {0};

        printf("mode %d: %02X\n", mode, read_byte(&s, mode));
    }
    return 0;
}
