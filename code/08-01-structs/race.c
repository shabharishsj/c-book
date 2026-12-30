#include <stdio.h>

struct runner {
    const char *name;
    int number;
    double seconds;
};

int main(void)
{
    struct runner race[] = {
        {"Ada", 7, 14.2},
        {"Bob", 3, 12.9},
        {"Mia", 9, 13.5}
    };
    int count = (int)(sizeof race / sizeof race[0]);

    for (int i = 0; i < count; i++) {
        int first = i;

        for (int k = i + 1; k < count; k++) {
            if (race[k].seconds < race[first].seconds) {
                first = k;
            }
        }

        struct runner kept = race[i];

        race[i] = race[first];
        race[first] = kept;
    }

    for (int i = 0; i < count; i++) {
        printf("%d. %-5s (%d) %.1f\n", i + 1, race[i].name, race[i].number, race[i].seconds);
    }
    return 0;
}
