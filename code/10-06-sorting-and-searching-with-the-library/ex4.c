#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_WORDS = 1000, WORD_SIZE = 32 };

struct entry {
    const char *word;
    int count;
};

/* The elements are the letters themselves: char[WORD_SIZE]. */
static int compare_words(const void *a, const void *b)
{
    return strcmp(a, b);
}

static int compare_entries(const void *a, const void *b)
{
    const struct entry *x = a;
    const struct entry *y = b;

    if (x->count != y->count) {
        return x->count > y->count ? -1 : 1;
    }
    return strcmp(x->word, y->word);
}

int main(void)
{
    static char words[MAX_WORDS][WORD_SIZE];
    static struct entry entries[MAX_WORDS];
    size_t n = 0;
    size_t used = 0;

    while (n < MAX_WORDS && scanf("%31s", words[n]) == 1) {
        n++;
    }
    qsort(words, n, sizeof words[0], compare_words);
    for (size_t i = 0; i < n; i++) {
        if (used > 0 && strcmp(entries[used - 1].word, words[i]) == 0) {
            entries[used - 1].count++;
        } else {
            entries[used] = (struct entry){words[i], 1};
            used++;
        }
    }
    qsort(entries, used, sizeof entries[0], compare_entries);
    for (size_t i = 0; i < used; i++) {
        printf("%d %s\n", entries[i].count, entries[i].word);
    }
    return 0;
}
