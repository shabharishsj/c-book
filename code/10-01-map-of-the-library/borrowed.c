#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char word[] = "library";

    word[0] = (char)toupper((unsigned char)word[0]);
    printf("%s has %zu letters\n", word, strlen(word));
    printf("-7 without its sign: %d\n", abs(-7));
    return EXIT_SUCCESS;
}
