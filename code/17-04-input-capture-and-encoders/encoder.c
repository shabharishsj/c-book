#include "encoder.h"

enum { LOST = 2 };

void encoder_update(struct encoder *e, bool a, bool b)
{
    static const signed char table[4][4] = {
        {0, -1, 1, LOST},
        {1, 0, LOST, -1},
        {-1, LOST, 0, 1},
        {LOST, 1, -1, 0}
    };
    unsigned int state = (unsigned int)a << 1 | (unsigned int)b;

    if (e->known) {
        int step = table[e->state][state];

        if (step == LOST) {
            e->errors++;
        } else {
            e->position += step;
        }
    }
    e->state = state;
    e->known = true;
}
