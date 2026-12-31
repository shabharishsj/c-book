#include <stdbool.h>
#include <stdio.h>

enum { PLACES = 2, MOST_TRIES = 3 };

struct candidate {
    bool good;
    int version;
    int tries;
    bool confirmed;
};

static int choose(const struct candidate c[PLACES])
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

int main(void)
{
    const struct candidate cases[][PLACES] = {
        {{true, 3, 1, true}, {true, 4, 0, false}},
        {{true, 3, 1, true}, {true, 4, 3, false}},
        {{true, 3, 1, true}, {true, 4, 3, true}},
        {{true, 5, 1, true}, {true, 4, 1, true}},
        {{false, 5, 1, true}, {true, 4, 1, true}},
        {{false, 5, 1, true}, {true, 4, 3, false}}
    };

    for (int i = 0; i < 6; i++) {
        int k = choose(cases[i]);

        printf("%s\n", k < 0 ? "none" : k == 0 ? "A" : "B");
    }
    return 0;
}
