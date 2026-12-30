#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* In alphabetical order: they are printed like this. */
enum header { ASSERT, CTYPE, LIMITS, MATH, STDDEF, STDINT, STDIO, STDLIB, STRING, HEADERS };

static const char *const header_names[HEADERS] = {
    [ASSERT] = "assert.h", [CTYPE] = "ctype.h", [LIMITS] = "limits.h",
    [MATH] = "math.h", [STDDEF] = "stddef.h", [STDINT] = "stdint.h",
    [STDIO] = "stdio.h", [STDLIB] = "stdlib.h", [STRING] = "string.h"
};

static const struct {
    const char *name;
    enum header header;
} entries[] = {
    {"printf", STDIO}, {"fopen", STDIO}, {"strlen", STRING}, {"memcpy", STRING},
    {"malloc", STDLIB}, {"exit", STDLIB}, {"isdigit", CTYPE}, {"sqrt", MATH},
    {"INT_MAX", LIMITS}, {"uint8_t", STDINT}, {"size_t", STDDEF}, {"assert", ASSERT}
};

enum { ENTRIES = sizeof entries / sizeof entries[0] };

static bool find_header(const char *name, enum header *header)
{
    for (int i = 0; i < ENTRIES; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            *header = entries[i].header;
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    bool needed[HEADERS] = {false};
    int result = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: headers NAME...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        enum header header = ASSERT;

        if (find_header(argv[i], &header)) {
            needed[header] = true;
        } else {
            fprintf(stderr, "unknown: %s\n", argv[i]);
            result = 1;
        }
    }
    for (int i = 0; i < HEADERS; i++) {
        if (needed[i]) {
            printf("#include <%s>\n", header_names[i]);
        }
    }
    return result;
}
