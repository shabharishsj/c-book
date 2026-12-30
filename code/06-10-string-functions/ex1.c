#include <stdio.h>
#include <string.h>

int main(void)
{
    char word[20] = "photo";

    strcat(word, "synthesis");
    printf("%zu %zu\n", strlen(word), sizeof word);
    printf("%s\n", strchr(word, 'o'));
    printf("%s\n", strrchr(word, 'o') + 1);
    printf("%d\n", strcmp(word, "photos") < 0);
    printf("%d\n", strstr(word, "tog") == word + 3);
    return 0;
}
