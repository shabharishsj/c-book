#include <assert.h>
#include "history.h"

void history_add(struct history *h, int value)
{
    h->readings[h->stored % HISTORY] = value;
    h->stored++;
}

int history_count(const struct history *h)
{
    return h->stored < HISTORY ? h->stored : HISTORY;
}

int history_get(const struct history *h, int i)
{
    assert(i >= 0 && i < history_count(h));
    return h->readings[(h->stored - history_count(h) + i) % HISTORY];
}

struct summary history_summary(const struct history *h)
{
    int count = history_count(h);
    int total = 0;
    struct summary s = {0};

    assert(count > 0);
    s.lowest = s.highest = history_get(h, 0);
    for (int i = 0; i < count; i++) {
        int value = history_get(h, i);

        s.lowest = value < s.lowest ? value : s.lowest;
        s.highest = value > s.highest ? value : s.highest;
        total += value;
    }
    s.average = (total + HISTORY / 2) / HISTORY;
    return s;
}
