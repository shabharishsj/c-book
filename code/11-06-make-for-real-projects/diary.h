#ifndef DIARY_H
#define DIARY_H

struct reading {
    int hour;
    int degrees;
};

void print_reading(const struct reading *r);

#endif
