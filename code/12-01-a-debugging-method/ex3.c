#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_WORDS 100
#define WORD_SIZE 31

static bool is_known(char words[][WORD_SIZE], int count, const char *word)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(words[i], word) == 0) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    static char words[MAX_WORDS][WORD_SIZE];
    char word[WORD_SIZE] = "";
    int count = 0;

    while (scanf("%30s", word) == 1) {
        if (is_known(words, count, word)) {
            continue;
        }
        if (count == MAX_WORDS) {
            fprintf(stderr, "too many words\n");
            return 1;
        }
        strcpy(words[count], word);
        count++;
        printf("%s\n", word);
    }
    return 0;
}
