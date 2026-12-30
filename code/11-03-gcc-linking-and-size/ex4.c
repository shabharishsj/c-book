#include <stdio.h>

enum kind { KIND_TEXT, KIND_DATA, KIND_BSS, KIND_OTHER, KIND_COUNT };

static enum kind kind_of(char letter)
{
    switch (letter) {
    case 'T':
    case 't':
    case 'R':
    case 'r':
        return KIND_TEXT;
    case 'D':
    case 'd':
        return KIND_DATA;
    case 'B':
    case 'b':
        return KIND_BSS;
    default:
        return KIND_OTHER;
    }
}

int main(void)
{
    static const char *const names[KIND_COUNT] = {
        [KIND_TEXT] = "text",
        [KIND_DATA] = "data",
        [KIND_BSS] = "bss",
        [KIND_OTHER] = "other",
    };
    unsigned long totals[KIND_COUNT] = {0};
    char line[300] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        unsigned long size = 0;
        char kind[8] = "";
        char name[100] = "";

        if (sscanf(line, "%*s %lx %7s %99s", &size, kind, name) == 3) {
            totals[kind_of(kind[0])] += size;
        }
    }
    for (int i = 0; i < KIND_COUNT; i++) {
        printf("%s %lu\n", names[i], totals[i]);
    }
    printf("flash %lu, ram %lu\n", totals[KIND_TEXT] + totals[KIND_DATA],
           totals[KIND_DATA] + totals[KIND_BSS]);
    return 0;
}
