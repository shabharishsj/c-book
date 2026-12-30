#include <stdio.h>

int main(void)
{
    char word[20] = "cat";

    for (size_t i = sizeof word; i > 0; i--) {
        printf("%c", word[i - 1] == '\0' ? '.' : word[i - 1]);
    }
    printf("\n");
    return 0;
}
