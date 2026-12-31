#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { NAME = 31, LINE = 200 };

/* NULL if the letters are wrong. */
static const char *type_for(const char *letters)
{
    if (strcmp(letters, "r") == 0) {
        return "const volatile uint32_t";
    }
    if (strcmp(letters, "rw") == 0 || strcmp(letters, "w") == 0) {
        return "volatile uint32_t";
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    char line[LINE];
    char name[NAME] = "";
    unsigned int offset = 0;
    unsigned int next = 0;                      /* here, the last one has ended */
    int number = 0;
    int gaps = 0;

    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 NAME\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char letters[4] = "";
        char rest[2] = "";

        number++;

        int parts = sscanf(line, "%30s 0x%x %3s %1s", name, &offset, letters, rest);
        const char *type = type_for(letters);

        if (parts != 3 || type == NULL || offset % 4 != 0 || offset < next) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 1;
        }
        if (number == 1) {
            printf("struct %s {\n", argv[1]);
        }
        if (offset > next) {
            printf("    uint32_t reserved%d[%u];\n", gaps, (offset - next) / 4);
            gaps++;
        }
        printf("    %s %s;\n", type, name);
        next = offset + 4;
    }
    if (number == 0) {
        fprintf(stderr, "no registers\n");
        return 1;
    }
    printf("};\n_Static_assert(offsetof(struct %s, %s) == 0x%02X, \"struct %s\");\n",
           argv[1], name, offset, argv[1]);
    return 0;
}
