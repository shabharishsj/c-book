#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

enum symbol { SYMBOL_BAD, SYMBOL_OFFERED, SYMBOL_PRIVATE, SYMBOL_NEEDED };

/* Reads "0000000000000004 T name" or "                 U name".
   name gets at most 31 characters. */
static enum symbol classify(const char *line, char name[32])
{
    char letter = ' ';

    if (sscanf(line, "%*x %c %31s", &letter, name) != 2
        && sscanf(line, " %c%*[ ]%31s", &letter, name) != 2) {
        return SYMBOL_BAD;
    }
    if (letter == 'U') {
        return SYMBOL_NEEDED;
    }
    if (!isalpha((unsigned char)letter)) {
        return SYMBOL_BAD;
    }
    return isupper((unsigned char)letter) ? SYMBOL_OFFERED : SYMBOL_PRIVATE;
}

int main(void)
{
    char name[32] = "";

    assert(classify("0000000000000032 T compute", name) == SYMBOL_OFFERED);
    assert(strcmp(name, "compute") == 0);
    assert(classify("0000000000000004 d secret", name) == SYMBOL_PRIVATE);
    assert(strcmp(name, "secret") == 0);
    assert(classify("                 U square", name) == SYMBOL_NEEDED);
    assert(strcmp(name, "square") == 0);
    assert(classify("parts.o:", name) == SYMBOL_BAD);
    printf("All tests passed.\n");
    return 0;
}
