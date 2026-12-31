#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST_TRIES = 3 };

struct slot {
    bool used;
    int version;
    int checksum_ok;
    int tries;
    int good;
};

static bool parse(const char *text, struct slot *s)
{
    char rest = 0;

    if (strcmp(text, "-") == 0) {
        return true;                            /* empty */
    }
    s->used = true;
    return sscanf(text, "%d:%d:%d:%d%c", &s->version, &s->checksum_ok, &s->tries,
                  &s->good, &rest) == 4
           && s->version >= 1 && s->version <= 999999
           && (s->checksum_ok == 0 || s->checksum_ok == 1)
           && s->tries >= 0 && s->tries <= 99 && (s->good == 0 || s->good == 1);
}

static bool can_start(const struct slot *s)
{
    return s->used && s->checksum_ok && (s->good || s->tries < MOST_TRIES);
}

int main(int argc, char *argv[])
{
    struct slot slots[2] = {0};
    int chosen = -1;

    if (argc != 3 || !parse(argv[1], &slots[0]) || !parse(argv[2], &slots[1])) {
        fprintf(stderr, "Usage: ex5 A B\n");
        return 2;
    }
    for (int i = 0; i < 2; i++) {
        if (can_start(&slots[i])
            && (chosen == -1 || slots[i].version > slots[chosen].version)) {
            chosen = i;
        }
    }
    if (chosen == -1) {
        printf("stay in bootloader\n");
        return 1;
    }
    printf("start %c", 'A' + chosen);
    if (!slots[chosen].good) {
        printf(", try %d", slots[chosen].tries + 1);
    }
    printf("\n");
    return 0;
}
