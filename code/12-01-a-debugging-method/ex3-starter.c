#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool is_known(char words[][10], int count, const char *word)
{
    for (int i = 0; i < count; i++) {
        if (strncmp(words[i], word, 9) == 0) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    char words[8][10] = {""};
    char word[31] = "";
    int count = 0;

    while (scanf("%30s", word) == 1) {
        if (!is_known(words, count, word) && count < 8) {
            snprintf(words[count], sizeof words[count], "%.9s", word);
            count++;
            printf("%s\n", word);
        }
    }
    return 0;
}
