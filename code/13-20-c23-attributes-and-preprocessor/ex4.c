#include <stdio.h>
#include <string.h>

static const char dictionary[] = {
#embed "words.txt" suffix(, 0) if_empty(0)
};

/* Prints the translation. false if the word is not there. */
[[nodiscard]] static bool print_translation(const char *word)
{
    size_t length = strlen(word);
    const char *line = dictionary;

    while (*line != '\0') {
        size_t line_length = strcspn(line, "\n");

        if (length < line_length && strncmp(line, word, length) == 0
            && line[length] == '=') {
            const char *start = line + length + 1;

            printf("%.*s\n", (int)(line_length - length - 1), start);
            return true;
        }
        line += line_length;
        if (*line == '\n') {
            line++;
        }
    }
    return false;
}

int main(void)
{
    char word[32] = {};

    while (fgets(word, sizeof word, stdin) != nullptr) {
        word[strcspn(word, "\n")] = '\0';
        if (!print_translation(word)) {
            printf("not found\n");
        }
    }
    return 0;
}
