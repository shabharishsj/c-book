#include <stdio.h>
#include <string.h>

static void greet(const char *name)
{
    char text[8];

    strcpy(text, name);         /* BROKEN: no check */
    printf("hello %s\n", text);
}

int main(int argc, char *argv[])
{
    greet(argc == 2 ? argv[1] : "Ada");
    return 0;
}
