#ifndef CLOCK_H
#define CLOCK_H

struct clock {
    int hour;
    int minute;
};

void clock_forward(struct clock *c, int minutes);
void clock_print(const struct clock *c);

#endif
