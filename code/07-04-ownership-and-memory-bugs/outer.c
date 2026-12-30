#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    char **words = calloc(2, sizeof *words);

    if (words == NULL) {
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        words[i] = malloc(8);
        if (words[i] != NULL) {
            strcpy(words[i], "word");
        }
    }
    printf("filled\n");
    free(words);
    return 0;
}
