#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Hands back a copy of text in new memory, or NULL.
   The caller must give it back with free. */
char *copy_of(const char *text)
{
    size_t size = strlen(text) + 1;
    char *copy = malloc(size);

    if (copy != NULL) {
        memcpy(copy, text, size);
    }
    return copy;
}

int main(void)
{
    char *name = copy_of("Ada");

    if (name == NULL) {
        return 1;
    }
    name[0] = 'I';
    printf("%s\n", name);
    free(name);
    return 0;
}
