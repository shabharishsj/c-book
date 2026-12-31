#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 1000, NAME = 61, DIGITS = 8 };

struct thing {
    unsigned int address;
    unsigned int size;
    bool in_flash;
    bool in_ram;
    char name[NAME];
};

/* false if the line is to be skipped. */
static bool parse(const char *line, struct thing *t)
{
    char size[DIGITS + 2] = "";
    char kind = 0;

    if (sscanf(line, "%x %9s %c %60s", &t->address, size, &kind, t->name) != 4
        || strlen(size) != DIGITS || sscanf(size, "%x", &t->size) != 1) {
        return false;
    }
    kind = (char)toupper((unsigned char)kind);
    t->in_flash = strchr("TRWVD", kind) != NULL;
    t->in_ram = strchr("BD", kind) != NULL;
    return t->in_flash || t->in_ram;
}

static bool known(const struct thing *things, int count, unsigned int address)
{
    for (int i = 0; i < count; i++) {
        if (things[i].address == address) {
            return true;
        }
    }
    return false;
}

static int by_size(const void *a, const void *b)
{
    const struct thing *x = a;
    const struct thing *y = b;

    if (x->size != y->size) {
        return x->size > y->size ? -1 : 1;
    }
    return strcmp(x->name, y->name);
}

int main(int argc, char *argv[])
{
    static struct thing things[MOST];
    char line[300];
    char *end = NULL;
    long wanted = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    unsigned int flash = 0;
    unsigned int ram = 0;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || wanted < 1 || wanted > MOST) {
        fprintf(stderr, "Usage: ex2 N\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        struct thing t = {0};

        if (!parse(line, &t) || known(things, count, t.address)) {
            continue;
        }
        if (count == MOST) {
            fprintf(stderr, "too many\n");
            return 1;
        }
        things[count] = t;
        count++;
        flash += t.in_flash ? t.size : 0;
        ram += t.in_ram ? t.size : 0;
    }
    qsort(things, (size_t)count, sizeof things[0], by_size);
    for (int i = 0; i < count && i < wanted; i++) {
        const struct thing *t = &things[i];

        printf("%6u %-9s %s\n", t->size,
               t->in_flash && t->in_ram ? "flash+ram" : t->in_ram ? "ram" : "flash", t->name);
    }
    printf("flash %u, ram %u\n", flash, ram);
    return 0;
}
