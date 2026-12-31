#include "choose.h"

int choose(const struct candidate c[PLACES])
{
    int best = -1;

    for (int i = 0; i < PLACES; i++) {
        bool possible = c[i].good && (c[i].confirmed || c[i].tries < MOST_TRIES);

        if (possible && (best < 0 || c[i].version > c[best].version)) {
            best = i;
        }
    }
    return best;
}
