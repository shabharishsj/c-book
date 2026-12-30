#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller must give the result back with free. */
char *join(const char *a, const char *b)
{
    return NULL;
}

int main(void)
{
    char *word = join("thermo", "stat");
    char *empty = join("", "");

    if (word == NULL || empty == NULL) {
        printf("no memory\n");
    } else {
        printf("%s [%s]\n", word, empty);
    }
    free(word);
    free(empty);
    return 0;
}
