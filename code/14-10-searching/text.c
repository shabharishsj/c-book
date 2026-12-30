#include <stdio.h>

/* The first place of the word in the text, or -1. */
static long find_word(const char *text, const char *word)
{
    for (long i = 0;; i++) {
        long k = 0;

        while (word[k] != '\0' && text[i + k] == word[k]) {
            k++;
        }
        if (word[k] == '\0') {
            return i;
        }
        if (text[i + k] == '\0') {
            return -1;
        }
    }
}

int main(void)
{
    printf("%ld\n", find_word("searching is easy", "is"));
    printf("%ld\n", find_word("aaaaaaaab", "aab"));
    printf("%ld\n", find_word("short", "shorter"));
    return 0;
}
