#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *copy_of(const char *text)
{
    size_t size = strlen(text) + 1;
    char *copy = malloc(size);

    if (copy != NULL) {
        memcpy(copy, text, size);
    }
    return copy;
}

void free_words(char **words, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        free(words[i]);
    }
    free(words);
}

int main(void)
{
    size_t count = 0;

    printf("How many? ");
    if (scanf("%zu", &count) != 1 || count < 1 || count > 100) {
        return 1;
    }

    char **words = calloc(count, sizeof *words);

    if (words == NULL) {
        return 1;
    }
    for (size_t i = 0; i < count; i++) {
        char buffer[31] = "";

        if (scanf("%30s", buffer) == 1) {
            words[i] = copy_of(buffer);
        }
        if (words[i] == NULL) {
            free_words(words, count);
            return 1;
        }
    }
    for (size_t i = count; i > 0; i--) {
        printf("%s\n", words[i - 1]);
    }
    free_words(words, count);
    return 0;
}
