#include <stdio.h>

void reverse(char text[])
{
    size_t length = sizeof text;

    for (size_t i = 0; i < length; i++) {
        char kept = text[i];

        text[i] = text[length - i];
        text[length - i] = kept;
    }
}

int main(void)
{
    char word[20] = "stressed";

    reverse(word);
    printf("%s\n", word);
    return 0;
}
