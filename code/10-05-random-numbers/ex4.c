#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { DAYS = 365, ROOMS = 20000 };

static int random_below(int n)
{
    unsigned total = (unsigned)RAND_MAX + 1u;
    unsigned usable = total / (unsigned)n * (unsigned)n;
    unsigned r = 0;

    do {
        r = (unsigned)rand();
    } while (r >= usable);
    return (int)(r % (unsigned)n);
}

/* One room: do at least two people share a birthday? */
static bool shared_birthday(long people)
{
    bool taken[DAYS] = {false};

    for (long i = 0; i < people; i++) {
        int day = random_below(DAYS);

        if (taken[day]) {
            return true;
        }
        taken[day] = true;
    }
    return false;
}

int main(int argc, char *argv[])
{
    char *end = NULL;
    long people = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int hits = 0;

    if (people < 2 || people > DAYS || *end != '\0') {
        fprintf(stderr, "Usage: ex4 PEOPLE (2 to 365)\n");
        return 2;
    }
    srand(1);
    for (int i = 0; i < ROOMS; i++) {
        hits += shared_birthday(people);
    }
    printf("%ld people: in about %ld of 10 rooms\n", people,
           lround(10.0 * hits / ROOMS));
    return 0;
}
