#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool is_good(const char *word)
{
    return word[strspn(word, "abcdefghijklmnopqrstuvwxyz")] == '\0';
}

int main(int argc, char *argv[])
{
    int wrong = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex3 WORD...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        if (!is_good(argv[i])) {
            fprintf(stderr, "wrong: %s\n", argv[i]);
            wrong++;
        }
    }
    printf("%d wrong\n", wrong);
    return wrong == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
