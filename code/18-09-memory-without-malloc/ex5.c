#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BLOCKS = 100, NAME = 16, MOST = 100000 };

struct block {
    char name[NAME];
    int begin;
    int size;
};

struct heap {
    struct block blocks[BLOCKS];                /* sorted by begin */
    int count;
    int size;
};

struct gaps {
    int count;
    int total;
    int largest;
};

/* The gap in front of block i. For i == count, the one at the end. */
static int gap_begin(const struct heap *h, int i)
{
    return i == 0 ? 0 : h->blocks[i - 1].begin + h->blocks[i - 1].size;
}

static int gap_size(const struct heap *h, int i)
{
    int end = i == h->count ? h->size : h->blocks[i].begin;

    return end - gap_begin(h, i);
}

static struct gaps examine(const struct heap *h)
{
    struct gaps g = {0};

    for (int i = 0; i <= h->count; i++) {
        int size = gap_size(h, i);

        g.count += size > 0;
        g.total += size;
        g.largest = size > g.largest ? size : g.largest;
    }
    return g;
}

static int find(const struct heap *h, const char *name)
{
    for (int i = 0; i < h->count; i++) {
        if (strcmp(h->blocks[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void take(struct heap *h, const char *name, int size)
{
    for (int i = 0; i <= h->count; i++) {
        if (gap_size(h, i) >= size) {
            struct block b = {.begin = gap_begin(h, i), .size = size};

            strcpy(b.name, name);
            memmove(&h->blocks[i + 1], &h->blocks[i],
                    (size_t)(h->count - i) * sizeof h->blocks[0]);
            h->blocks[i] = b;
            h->count++;
            printf("%s at %d\n", name, b.begin);
            return;
        }
    }

    struct gaps g = examine(h);

    printf("%s: no room (%d free, largest gap %d)\n", name, g.total, g.largest);
}

static void give_back(struct heap *h, int i)
{
    h->count--;
    memmove(&h->blocks[i], &h->blocks[i + 1], (size_t)(h->count - i) * sizeof h->blocks[0]);
}

int main(int argc, char *argv[])
{
    static struct heap h;
    char *end = NULL;
    long size = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    char line[100];
    int number = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || size < 1 || size > MOST) {
        fprintf(stderr, "Usage: ex5 SIZE\n");
        return 2;
    }
    h.size = (int)size;
    while (fgets(line, sizeof line, stdin) != NULL) {
        char command[8] = "";
        char name[NAME] = "";
        char rest[2] = "";
        int bytes = 0;
        int parts = sscanf(line, "%7s %15s %d %1s", command, name, &bytes, rest);
        int place = parts >= 2 ? find(&h, name) : -1;

        number++;
        if (parts == 3 && strcmp(command, "take") == 0 && bytes >= 1 && bytes <= MOST
            && place == -1 && h.count < BLOCKS) {
            take(&h, name, bytes);
        } else if (parts == 2 && strcmp(command, "free") == 0 && place != -1) {
            give_back(&h, place);
        } else if (parts == 1 && strcmp(command, "show") == 0) {
            struct gaps g = examine(&h);

            printf("used %d, free %d in %d gaps, largest %d\n", h.size - g.total, g.total,
                   g.count, g.largest);
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
