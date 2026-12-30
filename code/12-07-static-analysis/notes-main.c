#include <stdio.h>

#include "notes.h"

int main(void)
{
    struct note *n = note_load("poem.txt");

    if (n == NULL) {
        printf("cannot read the file\n");
        return 1;
    }
    printf("%d lines, %d characters on average\n", n->lines, note_average(n));
    note_free(n);
    return 0;
}
