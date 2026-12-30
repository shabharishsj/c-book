#include <stdio.h>
#include <string.h>

static void print_object(const char *source)
{
    int stem = (int)strlen(source) - 4 - 2;     /* without src/ and .c */

    printf("build/%.*s.o\n", stem, source + 4);
}

int main(void)
{
    print_object("src/main.c");
    print_object("src/list/node.c");
    return 0;
}
