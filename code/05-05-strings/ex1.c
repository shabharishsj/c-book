#include <stdio.h>

int main(void)
{
    char word[] = "sunflower";

    printf("%zu\n", sizeof word);
    word[8] = '\0';
    printf("%s\n", word);
    printf("%c\n", word[4]);
    printf("%zu\n", sizeof word);
    return 0;
}
