#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { PAGES = 2, MOST_SLOTS = 100, KEYS = 100, LARGEST = 9999 };

struct entry {
    int key;
    int value;
};

struct store {
    struct entry pages[PAGES][MOST_SLOTS];
    int used;                                   /* entries in the active page */
    int active;
    int slots;
    int erased;
};

/* The newest entry for this key, or NULL. */
static const struct entry *find(const struct store *s, int key)
{
    for (int i = s->used - 1; i >= 0; i--) {
        if (s->pages[s->active][i].key == key) {
            return &s->pages[s->active][i];
        }
    }
    return NULL;
}

static void compact(struct store *s)
{
    int other = (s->active + 1) % PAGES;
    int count = 0;

    for (int key = 0; key < KEYS; key++) {
        const struct entry *e = find(s, key);

        if (e != NULL) {
            s->pages[other][count] = *e;
            count++;
        }
    }
    /* Only now is the new page complete. The old one may go. */
    s->active = other;
    s->used = count;
    s->erased++;
}

static bool set(struct store *s, int key, int value)
{
    const struct entry *old = find(s, key);

    if (old != NULL && old->value == value) {
        return true;
    }
    if (s->used == s->slots) {
        compact(s);
    }
    if (s->used == s->slots) {
        return false;
    }
    s->pages[s->active][s->used] = (struct entry){key, value};
    s->used++;
    return true;
}

int main(int argc, char *argv[])
{
    static struct store s;
    char line[100];
    char *end = NULL;
    long slots = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    int number = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || slots < 2 || slots > MOST_SLOTS) {
        fprintf(stderr, "Usage: ex5 SLOTS\n");
        return 2;
    }
    s.slots = (int)slots;
    while (fgets(line, sizeof line, stdin) != NULL) {
        int key = 0;
        int value = 0;
        char rest[2] = "";

        number++;
        if (sscanf(line, "set %d %d %1s", &key, &value, rest) == 2 && key >= 0 && key < KEYS
            && value >= 0 && value <= LARGEST) {
            if (!set(&s, key, value)) {
                printf("full\n");
            }
        } else if (sscanf(line, "get %d %1s", &key, rest) == 1 && key >= 0 && key < KEYS) {
            const struct entry *e = find(&s, key);

            if (e != NULL) {
                printf("%d = %d\n", key, e->value);
            } else {
                printf("%d is not set\n", key);
            }
        } else if (strcmp(line, "stats\n") == 0) {
            printf("used %d of %d, erased %d\n", s.used, s.slots, s.erased);
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
