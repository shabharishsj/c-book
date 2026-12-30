#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

struct counts {
    long lines;
    long words;
    long characters;
};

/* Returns false if reading failed. */
static bool count_text(FILE *in, struct counts *c)
{
    /* your code here */
}

int main(void)
{
    struct counts c = {0};

    if (!count_text(stdin, &c)) {
        perror("stdin");
        return 1;
    }
    printf("%ld %ld %ld\n", c.lines, c.words, c.characters);
    return 0;
}
