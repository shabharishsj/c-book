#ifndef BUTTON_H
#define BUTTON_H

#include <stdbool.h>

enum { BUTTON_QUIET = 20 };             /* so many ms without a change */

enum button_event { BUTTON_NOTHING, BUTTON_PRESSED, BUTTON_RELEASED };

/* One for each button. Begin with {0}: it is released. */
struct button {
    bool down;                          /* what we believe */
    int different;                      /* for so long, the wire has said otherwise */
};

/* Call it once per millisecond. raw: is the button down at this moment? */
enum button_event button_update(struct button *b, bool raw);

#endif
