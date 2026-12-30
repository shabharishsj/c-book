#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *copy_of(const char *text)
{
    char *copy = malloc(strlen(text) + 1);

    if (copy != NULL) {
        strcpy(copy, text);
    }
    return copy;
}

int main(void)
{
    char *name = copy_of("Ada");

    name = copy_of("Grace");
    printf("%s\n", name == NULL ? "?" : name);
    free(name);
    return 0;
}
