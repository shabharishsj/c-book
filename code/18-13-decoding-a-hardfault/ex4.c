#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { MMARVALID = 1u << 7, BFARVALID = 1u << 15 };

static const struct {
    int bit;
    const char *name;
} reasons[] = {
    {0, "IACCVIOL"}, {1, "DACCVIOL"}, {7, "MMARVALID"}, {8, "IBUSERR"}, {9, "PRECISERR"},
    {10, "IMPRECISERR"}, {12, "STKERR"}, {15, "BFARVALID"}, {16, "UNDEFINSTR"},
    {17, "INVSTATE"}, {18, "INVPC"}, {24, "UNALIGNED"}, {25, "DIVBYZERO"}
};

/* false if not all four bytes are printable. */
static bool as_text(uint32_t address, char text[5])
{
    for (int i = 0; i < 4; i++) {
        text[i] = (char)(address >> 8 * i & 0xFF);
        if (text[i] < ' ' || text[i] > '~') {
            return false;
        }
    }
    text[4] = '\0';
    return true;
}

static void decode(uint32_t cfsr, uint32_t address)
{
    char text[5] = "";
    bool any = false;

    for (size_t i = 0; i < sizeof reasons / sizeof reasons[0]; i++) {
        if (cfsr >> reasons[i].bit & 1u) {
            printf("%s%s", any ? " " : "", reasons[i].name);
            any = true;
        }
    }
    if (!any) {
        printf("unknown");
    }
    if (cfsr & (MMARVALID | BFARVALID)) {
        printf(" at %08x", (unsigned)address);
        if (as_text(address, text)) {
            printf(": text \"%s\"", text);
        } else if (address < 0x100) {
            printf(": NULL pointer?");
        }
    }
    printf("\n");
}

static bool parse(const char *word, unsigned int *value)
{
    char rest[2] = "";

    return strncmp(word, "0x", 2) == 0 && strlen(word) <= 10
           && sscanf(word + 2, "%8x%1s", value, rest) == 1;
}

int main(void)
{
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char first[12] = "";
        char second[12] = "";
        char rest[2] = "";
        unsigned int cfsr = 0;
        unsigned int address = 0;

        number++;
        if (sscanf(line, "%11s %11s %1s", first, second, rest) != 2 || !parse(first, &cfsr)
            || !parse(second, &address)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        decode(cfsr, address);
    }
    return 0;
}
