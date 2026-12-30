#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

static jmp_buf place;

static void parse(const char *text)
{
    if (text[0] == '!') {
        longjmp(place, 1);              /* back to setjmp */
    }
}

static int load(const char *text)
{
    char *buffer = NULL;

    if (setjmp(place) != 0) {           /* we land here after the jump */
        printf("error, buffer: %s\n", buffer == NULL ? "none" : "is there");
        free(buffer);
        return 1;
    }
    buffer = malloc(100);
    if (buffer == NULL) {
        return 2;
    }
    parse(text);
    free(buffer);
    return 0;
}

int main(void)
{
    return load("!");
}
