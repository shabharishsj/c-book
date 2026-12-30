#include "table.h"

#include <stdlib.h>
#include <string.h>

enum { FIRST_PLACES = 8 };

static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

/* The arrow to the entry with this key, or the arrow at the end of its list. */
static struct entry **find(const struct table *t, const char *key, uint32_t hash)
{
    struct entry **arrow = &t->places[hash % t->place_count];

    while (*arrow != NULL
           && ((*arrow)->hash != hash || strcmp((*arrow)->key, key) != 0)) {
        arrow = &(*arrow)->next;
    }
    return arrow;
}

/* Hangs all entries into an array of another size. */
static bool resize(struct table *t, size_t place_count)
{
    struct entry **places = calloc(place_count, sizeof *places);

    if (places == NULL) {
        return false;
    }
    for (size_t i = 0; i < t->place_count; i++) {
        struct entry *e = t->places[i];

        while (e != NULL) {
            struct entry *next = e->next;
            struct entry **head = &places[e->hash % place_count];

            e->next = *head;
            *head = e;
            e = next;
        }
    }
    free(t->places);
    t->places = places;
    t->place_count = place_count;
    return true;
}

bool table_set(struct table *t, const char *key, int value)
{
    if (t->count >= t->place_count
        && !resize(t, t->place_count == 0 ? FIRST_PLACES : t->place_count * 2)) {
        return false;
    }

    uint32_t hash = hash_text(key);
    struct entry **arrow = find(t, key, hash);

    if (*arrow != NULL) {
        (*arrow)->value = value;
        return true;
    }

    struct entry *e = malloc(sizeof *e);
    char *copy = malloc(strlen(key) + 1);

    if (e == NULL || copy == NULL) {
        free(e);
        free(copy);
        return false;
    }
    strcpy(copy, key);
    *e = (struct entry){.key = copy, .value = value, .hash = hash};
    *arrow = e;
    t->count++;
    return true;
}

int *table_get(const struct table *t, const char *key)
{
    if (t->place_count == 0) {
        return NULL;
    }

    struct entry *e = *find(t, key, hash_text(key));

    return e != NULL ? &e->value : NULL;
}

bool table_remove(struct table *t, const char *key)
{
    if (t->place_count == 0) {
        return false;
    }

    struct entry **arrow = find(t, key, hash_text(key));
    struct entry *gone = *arrow;

    if (gone == NULL) {
        return false;
    }
    *arrow = gone->next;
    free(gone->key);
    free(gone);
    t->count--;
    return true;
}

void table_free(struct table *t)
{
    for (size_t i = 0; i < t->place_count; i++) {
        struct entry *e = t->places[i];

        while (e != NULL) {
            struct entry *next = e->next;

            free(e->key);
            free(e);
            e = next;
        }
    }
    free(t->places);
    *t = (struct table){0};
}
