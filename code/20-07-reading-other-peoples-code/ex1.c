#include <stdbool.h>
#include <stdio.h>

/* How many words are in the text? Only spaces separate them. */
static int count_words(const char *text)
{
    int words = 0;
    bool in_word = false;

    for (; *text != '\0'; text++) {
        if (*text == ' ') {
            in_word = false;
        } else if (!in_word) {
            in_word = true;             /* a new one begins here */
            words++;
        }
    }
    return words;
}

int main(void)
{
    printf("%d %d %d\n", count_words("to be or not"), count_words("  hello  "),
           count_words(""));
    return 0;
}
