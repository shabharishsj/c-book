#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool append_word(char ***words, size_t *count, size_t *capacity, const char *word)
{
    if (*count == *capacity) {
        size_t new_capacity = *capacity == 0 ? 4 : *capacity * 2;

        if (new_capacity > SIZE_MAX / sizeof **words) {
            return false;
        }

        char **larger = realloc(*words, new_capacity * sizeof *larger);

        if (larger == NULL) {
            return false;
        }
        *words = larger;
        *capacity = new_capacity;
    }

    size_t size = strlen(word) + 1;
    char *copy = malloc(size);

    if (copy == NULL) {
        return false;
    }
    memcpy(copy, word, size);
    (*words)[*count] = copy;
    *count += 1;
    return true;
}

int main(void)
{
    char **words = NULL;
    size_t count = 0;
    size_t capacity = 0;
    char buffer[31] = "";
    bool ok = true;

    while (ok && scanf("%30s", buffer) == 1) {
        ok = append_word(&words, &count, &capacity, buffer);
    }
    for (size_t i = count; i > 0; i--) {
        if (ok) {
            printf("%s%s", words[i - 1], i > 1 ? " " : "\n");
        }
        free(words[i - 1]);
    }
    free(words);
    return ok ? 0 : 1;
}
