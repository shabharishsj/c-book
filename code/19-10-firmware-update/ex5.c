#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { PLACES = 2, MOST_TRIES = 3 };

struct place {
    bool present;
    int version;
    bool works;
    bool confirmed;
    int tries;
};

static struct place places[PLACES] = {{.present = true, .version = 1, .works = true, .confirmed = true}};
static int running;

static int choose(void)
{
    int best = -1;

    for (int i = 0; i < PLACES; i++) {
        const struct place *p = &places[i];
        bool possible = p->present && (p->confirmed || p->tries < MOST_TRIES);

        if (possible && (best < 0 || p->version > places[best].version)) {
            best = i;
        }
    }
    return best;
}

/* The device starts, perhaps several times, until a program keeps running. */
static void start(void)
{
    for (;;) {
        struct place *p = NULL;

        running = choose();                     /* one confirmed program is always there */
        p = &places[running];
        if (p->confirmed) {
            printf("%c: version %d\n", 'A' + running, p->version);
            return;
        }
        p->tries++;
        if (p->works) {
            p->confirmed = true;
            printf("%c: version %d, confirmed\n", 'A' + running, p->version);
            return;
        }
        if (p->tries == MOST_TRIES) {
            printf("%c: version %d, failed %d times\n", 'A' + running, p->version, MOST_TRIES);
        }
    }
}

static void update(int version, const char *kind)
{
    struct place *other = &places[1 - running];

    if (version <= places[running].version) {
        printf("refused\n");
        return;
    }
    *other = (struct place){0};
    if (strcmp(kind, "damaged") == 0) {
        printf("damaged\n");
    } else {
        other->present = true;
        other->version = version;
        other->works = strcmp(kind, "good") == 0;
    }
    start();
}

int main(void)
{
    char line[100];

    start();
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char kind[9] = "";
        char rest[2] = "";
        int version = 0;

        if (sscanf(line, "update %d %8s %1s", &version, kind, rest) == 2 && version >= 1
            && version <= 1000000
            && (strcmp(kind, "good") == 0 || strcmp(kind, "bad") == 0
                || strcmp(kind, "damaged") == 0)) {
            update(version, kind);
        } else if (strcmp(line, "restart\n") == 0 || strcmp(line, "restart") == 0) {
            start();
        } else {
            fflush(stdout);
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
