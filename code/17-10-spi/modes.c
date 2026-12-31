#include <stdbool.h>
#include <stdio.h>

/* A slave with mode 0. Its first bit is there from the beginning. At each
   falling edge after the first rising one, the next bit follows. */
struct slave {
    unsigned int bits;
    bool sck;
    bool has_risen;
};

static void set_clock(struct slave *s, bool sck)
{
    if (!s->sck && sck) {
        s->has_risen = true;
    } else if (s->sck && !sck && s->has_risen) {
        s->bits = s->bits << 1 & 0xFF;
    }
    s->sck = sck;
}

/* late: we look a moment after the edge, and otherwise a moment before it. */
static unsigned int read_byte(int mode, bool late)
{
    bool quiet = mode >= 2;
    int reading_edge = mode % 2;                /* 0: the first, 1: the second */
    struct slave s = {.bits = 0x9A, .sck = quiet};
    unsigned int result = 0;

    for (int i = 0; i < 16; i++) {              /* 16 edges */
        unsigned int before = s.bits >> 7 & 1;

        set_clock(&s, !s.sck);
        if (i % 2 == reading_edge) {
            result = result << 1 | (late ? s.bits >> 7 & 1 : before);
        }
    }
    return result;
}

int main(void)
{
    for (int mode = 0; mode < 4; mode++) {
        printf("mode %d: %02X or %02X\n", mode, read_byte(mode, false), read_byte(mode, true));
    }
    return 0;
}
