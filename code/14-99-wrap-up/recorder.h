#ifndef RECORDER_H
#define RECORDER_H

#include "ring.h"

enum { NOTES = 16, NOTE = 40 };

_Static_assert(RING_SIZE_OK(NOTES), "NOTES must be a power of two");

struct note {
    int minute;
    char text[NOTE];
};

/* A flight recorder: the last NOTES things that have happened. Start with {0}. */
struct recorder {
    struct note notes[NOTES];
    struct ring ring;
};

/* Like printf. A text that is too long is cut off. */
__attribute__((format(printf, 3, 4)))
void recorder_add(struct recorder *r, int minute, const char *format, ...);

int recorder_count(const struct recorder *r);

/* i = 0 is the oldest note that is still there. */
const struct note *recorder_get(const struct recorder *r, int i);

#endif
