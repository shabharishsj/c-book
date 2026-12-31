#include <stdio.h>

static void stuff(const char *bits)
{
    int equal = 0;
    char before = '\0';

    for (; *bits != '\0'; bits++) {
        equal = *bits == before ? equal + 1 : 1;
        before = *bits;
        putchar(*bits);
        if (equal == 5) {
            before = *bits == '0' ? '1' : '0';          /* the additional bit */
            printf("[%c]", before);
            equal = 1;
        }
    }
    putchar('\n');
}

int main(void)
{
    stuff("0010000000011");
    stuff("1111100001");
    return 0;
}
