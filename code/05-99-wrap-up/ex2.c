#include <stdio.h>

enum { WIDTH = 20 };

size_t text_length(const char text[])
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

int main(void)
{
    char text[] = "the quick brown fox  jumps over the lazy dog";
    char longest[WIDTH] = "";
    char word[WIDTH] = "";
    int words = 0;
    size_t used = 0;

    for (size_t i = 0; i <= text_length(text); i++) {
        if (text[i] != ' ' && text[i] != '\0') {
            if (used < WIDTH - 1) {
                word[used] = text[i];
                used++;
            }
        } else if (used > 0) {
            words++;
            word[used] = '\0';
            if (used > text_length(longest)) {
                for (size_t k = 0; k <= used; k++) {
                    longest[k] = word[k];
                }
            }
            used = 0;
        }
    }
    printf("%d words\n", words);
    printf("longest: %s (%zu)\n", longest, text_length(longest));
    return 0;
}
