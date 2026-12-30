#include <stdio.h>

#include "ex4-text.h"

int main(void)
{
    char line[1000] = "";
    size_t total = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        total += count_words(line);
    }
    printf("%zu words\n", total);
    return 0;
}
