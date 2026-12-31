#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct instruction {
    const char *name;
    unsigned int alignment;
    bool tolerant;                      /* unaligned is possible on the M3 */
};

static const struct instruction all[] = {
    {"ldrb", 1, true}, {"ldrh", 2, true}, {"ldr", 4, true},
    {"ldrd", 4, false}, {"ldm", 4, false}
};

/* NULL if it is unknown. */
static const struct instruction *find(const char *name)
{
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) {
        if (strcmp(all[i].name, name) == 0) {
            return &all[i];
        }
    }
    return NULL;
}

static const char *result(const struct instruction *in, unsigned int address, bool m3)
{
    bool peripheral = address >= 0x40000000 && address <= 0x5FFFFFFF;

    if (address % in->alignment == 0) {
        return "ok";
    }
    return m3 && in->tolerant && !peripheral ? "slow" : "fault";
}

int main(int argc, char *argv[])
{
    char line[100];
    int number = 0;
    bool any_fault = false;

    if (argc != 2 || (strcmp(argv[1], "m0") != 0 && strcmp(argv[1], "m3") != 0)) {
        fprintf(stderr, "Usage: ex4 m0|m3\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[8] = "";
        char rest[2] = "";
        unsigned int address = 0;
        const struct instruction *in = NULL;

        number++;
        if (sscanf(line, "%7s %x %1s", name, &address, rest) == 2) {
            in = find(name);
        }
        if (in == NULL) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        const char *what = result(in, address, strcmp(argv[1], "m3") == 0);

        printf("%s 0x%08X: %s\n", name, address, what);
        any_fault = any_fault || strcmp(what, "fault") == 0;
    }
    return any_fault ? 1 : 0;
}
