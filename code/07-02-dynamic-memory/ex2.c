#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The caller must give the result back with free. */
char *join(const char *a, const char *b)
{
    size_t length_a = strlen(a);
    size_t length_b = strlen(b);
    char *result = malloc(length_a + length_b + 1);

    if (result == NULL) {
        return NULL;
    }
    memcpy(result, a, length_a);
    memcpy(result + length_a, b, length_b + 1);
    return result;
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
