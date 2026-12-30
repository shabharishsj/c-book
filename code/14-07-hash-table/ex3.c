#include <stdio.h>
#include <stdlib.h>

struct entry {
    unsigned int key;
    struct entry *next;
};

static struct entry **places;
static unsigned int place_count = 4;

static void insert(struct entry *e)
{
    struct entry **head = &places[e->key % place_count];

    e->next = *head;
    *head = e;
}

static int grow(void)
{
    struct entry **old = places;
    unsigned int old_count = place_count;
    struct entry **bigger = calloc(place_count * 2, sizeof *bigger);

    if (bigger == NULL) {
        return 0;
    }
    places = bigger;
    place_count *= 2;
    for (unsigned int i = 0; i < old_count; i++) {
        struct entry *e = old[i];

        while (e != NULL) {
            struct entry *next = e->next;

            insert(e);
            e = next;
        }
    }
    free(old);
    return 1;
}

static int is_there(unsigned int key)
{
    for (const struct entry *e = places[key % place_count]; e != NULL; e = e->next) {
        if (e->key == key) {
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    static struct entry entries[16];
    int missing = 0;

    places = calloc(place_count, sizeof *places);
    if (places == NULL) {
        return 1;
    }
    for (unsigned int i = 0; i < 16; i++) {
        entries[i].key = i * 3;
        insert(&entries[i]);
    }
    if (!grow()) {
        free(places);
        return 1;
    }
    for (unsigned int i = 0; i < 16; i++) {
        missing += !is_there(i * 3);
    }
    printf("missing: %d\n", missing);
    free(places);
    return 0;
}
