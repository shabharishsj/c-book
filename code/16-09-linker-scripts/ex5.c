#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 100, NAME = 31, LINE = 200, LARGEST = 1000000 };
enum kind { VECTORS, TEXT, DATA, BSS, KINDS };

struct piece {
    enum kind kind;
    char name[NAME];
    uint32_t size;
};

struct memory {
    const char *name;
    uint32_t begin;
    uint32_t length;
    uint32_t used;
};

/* Aligns, puts it down, and returns the address. */
static uint32_t put_down(struct memory *m, uint32_t size)
{
    uint32_t place = (m->used + 3) & ~3u;

    m->used = place + size;
    return m->begin + place;
}

/* false for a wrong line. */
static bool parse(const char *line, struct piece *p)
{
    static const char *const names[KINDS] = {"vectors", "text", "data", "bss"};
    char kind[NAME] = "";
    char rest[2] = "";
    long size = 0;

    if (sscanf(line, "%30s %30s %ld %1s", kind, p->name, &size, rest) != 3
        || size < 1 || size > LARGEST) {
        return false;
    }
    p->size = (uint32_t)size;
    for (int k = 0; k < KINDS; k++) {
        if (strcmp(kind, names[k]) == 0) {
            p->kind = (enum kind)k;
            return true;
        }
    }
    return false;
}

static void link_all(const struct piece *pieces, int count, struct memory *flash,
                     struct memory *ram)
{
    for (int kind = 0; kind < KINDS; kind++) {
        for (int i = 0; i < count; i++) {
            const struct piece *p = &pieces[i];

            if (p->kind != (enum kind)kind) {
                continue;
            }

            bool in_ram = p->kind == DATA || p->kind == BSS;

            printf("%s 0x%08X", p->name, (unsigned)put_down(in_ram ? ram : flash, p->size));
            if (p->kind == DATA) {
                printf(" load 0x%08X", (unsigned)put_down(flash, p->size));
            }
            printf("\n");
        }
    }
}

static bool check(const struct memory *m)
{
    if (m->used <= m->length) {
        return true;
    }
    printf("region %s overflowed by %u bytes\n", m->name, (unsigned)(m->used - m->length));
    return false;
}

int main(void)
{
    static struct piece pieces[MOST];
    struct memory flash = {"flash", 0, 64 * 1024, 0};
    struct memory ram = {"ram", 0x20000000, 20 * 1024, 0};
    char line[LINE];
    int count = 0;
    bool has_vectors = false;

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &pieces[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        has_vectors = has_vectors || pieces[count].kind == VECTORS;
        count++;
    }
    if (!has_vectors) {
        printf("no vectors\n");
        return 1;
    }
    link_all(pieces, count, &flash, &ram);
    printf("flash %u, ram %u\n", (unsigned)flash.used, (unsigned)ram.used);

    bool flash_ok = check(&flash);
    bool ram_ok = check(&ram);

    return flash_ok && ram_ok ? 0 : 1;
}
