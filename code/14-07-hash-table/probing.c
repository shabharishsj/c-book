#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { PLACES = 8 };

/* A bad hash function on purpose, so that there are collisions. */
static size_t hash_text(const char *text)
{
    return (unsigned char)text[0];
}

static const char *places[PLACES];

static bool insert(const char *key)
{
    for (size_t i = 0; i < PLACES; i++) {
        size_t place = (hash_text(key) + i) % PLACES;

        if (places[place] == NULL) {
            places[place] = key;
            return true;
        }
        if (strcmp(places[place], key) == 0) {
            return true;                /* already there */
        }
    }
    return false;                       /* full */
}

int main(void)
{
    const char *const words[] = {"ant", "bee", "ape", "auk"};

    for (int i = 0; i < 4; i++) {
        insert(words[i]);
    }
    for (int i = 0; i < PLACES; i++) {
        printf("%d: %s\n", i, places[i] != NULL ? places[i] : "-");
    }
    return 0;
}
