#ifndef SAMPLES_H
#define SAMPLES_H

#include <limits.h>

enum { SAMPLES = 8, SAMPLE_MISSING = INT_MIN };

/** The last measurements, in tenths of a degree. Begin with samples_clear. */
struct samples {
    int values[SAMPLES];
    unsigned int count;                 /**< how many were ever added */
    int lowest;                         /**< since samples_clear */
    int highest;
};

/** Forgets everything. */
void samples_clear(struct samples *s);

/** Adds a value or SAMPLE_MISSING. If it is full, the oldest one drops out. */
void samples_add(struct samples *s, int tenths);

/** How many are stored, at most SAMPLES. */
int samples_stored(const struct samples *s);

/** Number i, 0 is the oldest. i must be below samples_stored. */
int samples_get(const struct samples *s, int i);

#endif
