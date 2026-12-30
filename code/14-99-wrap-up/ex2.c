#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WORD = 31, MOST = 50, FIRST_PLACES = 64 };

struct entry {
    char word[WORD];
    long times;
    struct entry *next;
};

struct table {
    struct entry **places;
    size_t place_count;
    size_t count;
};

static uint32_t hash_text(const char *text)
{
    uint32_t hash = 2166136261U;

    for (; *text != '\0'; text++) {
        hash ^= (unsigned char)*text;
        hash *= 16777619U;
    }
    return hash;
}

static bool grow(struct table *t)
{
    size_t bigger = t->place_count == 0 ? FIRST_PLACES : t->place_count * 2;
    struct entry **places = calloc(bigger, sizeof *places);

    if (places == NULL) {
        return false;
    }
    for (size_t i = 0; i < t->place_count; i++) {
        for (struct entry *e = t->places[i], *next; e != NULL; e = next) {
            struct entry **head = &places[hash_text(e->word) % bigger];

            next = e->next;
            e->next = *head;
            *head = e;
        }
    }
    free(t->places);
    t->places = places;
    t->place_count = bigger;
    return true;
}

static bool count_word(struct table *t, const char *word)
{
    if (t->count >= t->place_count && !grow(t)) {
        return false;
    }

    struct entry **arrow = &t->places[hash_text(word) % t->place_count];

    while (*arrow != NULL && strcmp((*arrow)->word, word) != 0) {
        arrow = &(*arrow)->next;
    }
    if (*arrow == NULL) {
        *arrow = calloc(1, sizeof **arrow);
        if (*arrow == NULL) {
            return false;
        }
        strcpy((*arrow)->word, word);
        t->count++;
    }
    (*arrow)->times++;
    return true;
}

/* Does a belong in front of b in the output? */
static bool before(const struct entry *a, const struct entry *b)
{
    return a->times != b->times ? a->times > b->times : strcmp(a->word, b->word) < 0;
}

/* A heap with the entry on top that would come LAST in the output. */
static void sink(const struct entry **heap, int count, int i)
{
    while (2 * i + 1 < count) {
        int child = 2 * i + 1;

        if (child + 1 < count && before(heap[child], heap[child + 1])) {
            child++;
        }
        if (!before(heap[i], heap[child])) {
            return;
        }

        const struct entry *help = heap[i];

        heap[i] = heap[child];
        heap[child] = help;
        i = child;
    }
}

static void put(const struct entry **heap, int *count, const struct entry *e)
{
    int i = (*count)++;

    while (i > 0 && before(heap[(i - 1) / 2], e)) {
        heap[i] = heap[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    heap[i] = e;
}

static void print_most(const struct table *t, int k)
{
    const struct entry *heap[MOST];
    const struct entry *result[MOST];
    int count = 0;

    for (size_t i = 0; i < t->place_count; i++) {
        for (const struct entry *e = t->places[i]; e != NULL; e = e->next) {
            if (count < k) {
                put(heap, &count, e);
            } else if (before(e, heap[0])) {
                heap[0] = e;
                sink(heap, count, 0);
            }
        }
    }

    int found = count;

    while (count > 0) {
        result[count - 1] = heap[0];
        heap[0] = heap[--count];
        sink(heap, count, 0);
    }
    for (int i = 0; i < found; i++) {
        printf("%ld %s\n", result[i]->times, result[i]->word);
    }
}

static void free_all(struct table *t)
{
    for (size_t i = 0; i < t->place_count; i++) {
        for (struct entry *e = t->places[i], *next; e != NULL; e = next) {
            next = e->next;
            free(e);
        }
    }
    free(t->places);
}

int main(int argc, char **argv)
{
    struct table t = {0};
    char word[WORD] = "";
    char *end = NULL;
    long k = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    bool ok = true;

    if (k < 1 || k > MOST || *end != '\0') {
        printf("how many?\n");
        return 2;
    }
    while (ok && scanf("%30s", word) == 1) {
        ok = count_word(&t, word);
    }
    if (ok) {
        print_most(&t, (int)k);
    } else {
        printf("no memory\n");
    }
    free_all(&t);
    return ok ? 0 : 1;
}
