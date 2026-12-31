#include <stdbool.h>
#include <stdio.h>

enum { MOST = 200, NAME = 32 };

struct function {
    unsigned int begin;
    unsigned int size;
    char name[NAME];
};

static struct function functions[MOST];
static int count;

static const struct function *find(unsigned int address)
{
    for (int i = 0; i < count; i++) {
        if (address >= functions[i].begin && address - functions[i].begin < functions[i].size) {
            return &functions[i];
        }
    }
    return NULL;
}

static void print(const char *what, unsigned int address)
{
    const struct function *f = find(address);

    if (f == NULL) {
        printf("%s ?\n", what);
    } else {
        printf("%s %s+0x%x\n", what, f->name, address - f->begin);
    }
}

static bool read_symbols(const char *name)
{
    FILE *file = fopen(name, "r");
    char line[200];
    bool ok = file != NULL;

    while (ok && fgets(line, sizeof line, file) != NULL) {
        struct function *f = &functions[count];
        char rest[2] = "";

        ok = count < MOST
             && sscanf(line, "%8x %8x %31s %1s", &f->begin, &f->size, f->name, rest) == 3;
        count += ok;
    }
    if (file != NULL) {
        fclose(file);
    }
    return ok;
}

int main(int argc, char *argv[])
{
    char line[100];
    int number = 0;

    if (argc != 2 || !read_symbols(argv[1])) {
        fprintf(stderr, "Usage: ex5 SYMBOLS\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char rest[2] = "";
        unsigned int word = 0;
        const struct function *f = NULL;

        number++;
        if (sscanf(line, "%8x%1s", &word, rest) != 1) {
            fprintf(stderr, "wrong input\n");
            return 2;
        }
        if (number == 1) {
            print("pc", word);
            continue;
        }
        if (number == 2) {
            print("lr", word & ~1u);
            continue;
        }
        f = find(word & ~1u);
        if (word & 1u && f != NULL && (word & ~1u) != f->begin) {
            print("stack", word & ~1u);
        }
    }
    if (number < 2) {
        fprintf(stderr, "wrong input\n");
        return 2;
    }
    return 0;
}
