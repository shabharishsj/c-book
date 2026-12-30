#include <stdio.h>
#include <string.h>

static void print_object(const char *source)
{
    size_t length = strlen(source);

    if (length < 7 || strncmp(source, "src/", 4) != 0
        || strcmp(source + length - 2, ".c") != 0) {
        printf("%s\n", source);
        return;
    }
    printf("build/%.*s.o\n", (int)(length - 6), source + 4);
}

int main(void)
{
    print_object("src/main.c");
    print_object("docs/readme.txt");
    print_object("src/.c");
    print_object("src/list/node.c");
    return 0;
}
