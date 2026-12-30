#include <stdio.h>

static const char poem[] = {
#embed "poem.txt" suffix(, 0) if_empty(0)
};

int main(void)
{
    int lines = 0;

    for (const char *p = poem; *p != '\0'; p++) {
        if (*p == '\n') {
            lines++;
        }
        putchar(*p);
    }
    printf("%d lines\n", lines);
    return 0;
}
