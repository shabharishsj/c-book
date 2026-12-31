#ifndef CHOOSE_H
#define CHOOSE_H

#include <stdbool.h>
#include <stdint.h>

#include "image.h"

enum { MOST_TRIES = 3 };

/* What the bootloader knows about one place. */
struct candidate {
    bool good;                                  /* header and CRC are right */
    uint32_t version;
    uint32_t tries;                             /* started so many times without success */
    bool confirmed;                             /* the program has said: I work */
};

/* The place that should be started, or -1 if there is none. */
int choose(const struct candidate c[PLACES]);

#endif
