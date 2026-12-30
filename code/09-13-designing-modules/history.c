#include "history.h"

void history_add(struct history *h, int value)
{
    h->values[h->next] = value;
    h->next = (h->next + 1) % HISTORY_SIZE;
    if (h->count < HISTORY_SIZE) {
        h->count++;
    }
}

int history_count(const struct history *h)
{
    return h->count;
}

bool history_average(const struct history *h, int *average)
{
    int count = history_count(h);
    long sum = 0;

    if (count == 0) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        sum += h->values[i];
    }
    *average = (int)(sum / count);
    return true;
}
