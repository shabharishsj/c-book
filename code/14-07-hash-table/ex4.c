#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "table.h"

static int compare(const void *a, const void *b)
{
    const struct entry *x = *(const struct entry *const *)a;
    const struct entry *y = *(const struct entry *const *)b;

    if (x->value != y->value) {
        return x->value > y->value ? -1 : 1;
    }
    return strcmp(x->key, y->key);
}

static bool count_words(struct table *t)
{
    char word[31] = "";

    while (scanf("%30s", word) == 1) {
        int *times = table_get(t, word);

        if (times != NULL) {
            (*times)++;
        } else if (!table_set(t, word, 1)) {
            return false;
        }
    }
    return true;
}

static bool print_frequent(const struct table *t)
{
    const struct entry **found = malloc((t->count + 1) * sizeof *found);
    size_t n = 0;

    if (found == NULL) {
        return false;
    }
    for (size_t i = 0; i < t->place_count; i++) {
        for (const struct entry *e = t->places[i]; e != NULL; e = e->next) {
            if (e->value > 1) {
                found[n++] = e;
            }
        }
    }
    qsort(found, n, sizeof found[0], compare);
    for (size_t i = 0; i < n; i++) {
        printf("%d %s\n", found[i]->value, found[i]->key);
    }
    if (n == 0) {
        printf("no word twice\n");
    }
    free(found);
    return true;
}

int main(void)
{
    struct table t = {0};
    bool ok = count_words(&t) && print_frequent(&t);

    table_free(&t);
    return ok ? 0 : 1;
}
