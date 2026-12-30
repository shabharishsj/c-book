#include <stdio.h>

enum { WIDTH = 5 };

size_t text_length(const char text[])
{
    return sizeof text;
}

int main(void)
{
    char text[] = "the quick brown fox  jumps over the lazy dog";
    char longest[WIDTH] = "";
    char word[WIDTH] = "";
    int words = 0;
    size_t used = 0;

    for (size_t i = 0; i < text_length(text); i++) {
        if (text[i] != ' ' && text[i] != '\0') {
            word[used] = text[i];
            used++;
        } else {
            words++;
            if (used >= text_length(longest)) {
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
