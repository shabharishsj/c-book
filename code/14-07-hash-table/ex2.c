#include <stdio.h>
#include <string.h>

enum { PLACES = 4 };

struct entry {
    const char *key;
    int value;
    struct entry *next;
};

static struct entry *places[PLACES];

static size_t place_of(const char *key)
{
    return strlen(key) % PLACES;            /* bad, but easy to follow */
}

static void insert(struct entry *e)
{
    size_t place = place_of(e->key);

    e->next = places[place];
    places[place] = e;
}

static const struct entry *find(const char *key, int *steps)
{
    for (const struct entry *e = places[place_of(key)]; e != NULL; e = e->next) {
        (*steps)++;
        if (strcmp(e->key, key) == 0) {
            return e;
        }
    }
    return NULL;
}

int main(void)
{
    static struct entry entries[] = {
        {"iron", 26, NULL}, {"gold", 79, NULL}, {"zinc", 30, NULL}, {"tin", 50, NULL},
    };
    const char *const wanted[] = {"iron", "zinc", "tin", "lead", "mercury"};

    for (int i = 0; i < 4; i++) {
        insert(&entries[i]);
    }
    for (int i = 0; i < 5; i++) {
        int steps = 0;
        const struct entry *e = find(wanted[i], &steps);

        printf("%s: %d after %d steps\n", wanted[i], e != NULL ? e->value : 0, steps);
    }
    return 0;
}
