#ifndef HISTORY_H
#define HISTORY_H

enum { HISTORY = 12 };          /* so many readings are kept: 2 hours */

/* A ring: the last HISTORY readings. Start with {0}. */
struct history {
    int readings[HISTORY];
    int stored;                 /* all since the start, also the overwritten ones */
};

struct summary {
    int lowest;
    int highest;
    int average;
};

void history_add(struct history *h, int value);
int history_count(const struct history *h);

/* i = 0 is the oldest reading that is still there. */
int history_get(const struct history *h, int i);

/* There must be at least one reading. */
struct summary history_summary(const struct history *h);

#endif
