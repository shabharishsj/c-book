#include <stdio.h>

size_t text_length(const char text[])
{
    size_t n = 0;

    while (text[n] != '\0') {
        n++;
    }
    return n;
}

void reverse(char text[])
{
    size_t length = text_length(text);

    for (size_t i = 0; i < length / 2; i++) {
        char kept = text[i];

        text[i] = text[length - 1 - i];
        text[length - 1 - i] = kept;
    }
}

int main(void)
{
    char word[20] = "stressed";

    reverse(word);
    printf("%s\n", word);
    return 0;
}
