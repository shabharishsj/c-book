#include <stdio.h>
#include <string.h>

int main(void)
{
    char word[] = "né";
    size_t length = strlen(word);

    for (size_t i = 0; i < length / 2; i++) {
        char kept = word[i];

        word[i] = word[length - 1 - i];
        word[length - 1 - i] = kept;
    }
    for (size_t i = 0; i < length; i++) {
        printf("%02x ", (unsigned int)(unsigned char)word[i]);
    }
    printf("\n");
    return 0;
}
