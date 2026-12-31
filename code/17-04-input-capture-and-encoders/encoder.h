#ifndef ENCODER_H
#define ENCODER_H

#include <stdbool.h>

/* Begin with {0}, and call encoder_update once with the present levels. */
struct encoder {
    int position;                       /* in quarter steps */
    int errors;                         /* both bits changed at once */
    unsigned int state;                 /* A and B, as a number from 0 to 3 */
    bool known;
};

void encoder_update(struct encoder *e, bool a, bool b);

#endif
