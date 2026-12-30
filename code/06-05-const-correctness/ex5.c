#include <assert.h>
#include <stdio.h>

const char *longest_word(const char *text, size_t *length)
{
    const char *best = NULL;

    *length = 0;
    while (*text != '\0') {
        while (*text == ' ') {
            text++;
        }

        const char *start = text;

        while (*text != ' ' && *text != '\0') {
            text++;
        }
        if ((size_t)(text - start) > *length) {
            best = start;
            *length = (size_t)(text - start);
        }
    }
    return best;
}

int main(void)
{
    const char *line = "to be or not to be that is the question";
    size_t length = 99;
    const char *word = longest_word("   ", &length);

    assert(word == NULL && length == 0);

    word = longest_word("ab cd", &length);
    assert(word != NULL && word[0] == 'a' && length == 2);

    word = longest_word(line, &length);
    if (word != NULL) {
        printf("%.*s (%zu)\n", (int)length, word, length);
    }
    return 0;
}
