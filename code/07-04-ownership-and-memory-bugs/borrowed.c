#include <stdio.h>
#include <stdlib.h>
#include <string.h>

size_t length_of(char *text)
{
    size_t n = strlen(text);

    free(text);    /* "tidying up" */
    return n;
}

int main(void)
{
    char *name = malloc(8);

    if (name == NULL) {
        return 1;
    }
    strcpy(name, "Ada");
    printf("%zu\n", length_of(name));
    free(name);
    return 0;
}
