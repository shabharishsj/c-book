#include <stdio.h>

#include "ex4-text.h"

int main(void)
{
    char line[1000] = "";
    size_t most = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        size_t count = count_words(line);

        if (count > most) {
            most = count;
        }
    }
    printf("%zu in one line\n", most);
    return 0;
}
