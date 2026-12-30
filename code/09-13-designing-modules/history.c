#include "history.h"

void history_add(struct history *h, int value)
{
    h->values[h->added % HISTORY_SIZE] = value;
    h->added++;
}

int history_count(const struct history *h)
{
    return h->added < HISTORY_SIZE ? h->added : HISTORY_SIZE;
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
