#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int wrong = 0;

static void report(void)
{
    printf("%d wrong", wrong);
    exit(wrong);
}

static void check(const char *word)
{
    if (word[strspn(word, "abcdefghijklmnopqrstuvwxyz")] != '\0') {
        fprintf(stderr, "wrong: %s\n", word);
        wrong++;
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char *argv[])
{
    if (atexit(report) != 0) {
        return EXIT_FAILURE;
    }
    if (argc < 2) {
        abort();
    }
    for (int i = 1; i < argc; i++) {
        check(argv[i]);
    }
    return EXIT_SUCCESS;
}
