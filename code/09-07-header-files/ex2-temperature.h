#ifndef TEMPERATURE_H
#define TEMPERATURE_H

enum place { PLACE_KITCHEN, PLACE_GARDEN, PLACE_COUNT };

struct reading {
    enum place place;
    int tenths;                 /* tenths of a degree */
};

const char *place_name(enum place place);

/* The temperature of r plus tenths. Does not change r. */
int reading_warmer(const struct reading *r, int tenths);

void reading_print(const struct reading *r);

#endif
