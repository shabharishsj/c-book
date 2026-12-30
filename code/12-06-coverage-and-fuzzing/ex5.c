#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LENGTH = 6, LIMIT = 1000000 };

/* How many characters are right, from the beginning? */
static int steps(const char *word)
{
    static const char secret[] = "sesame";
    int n = 0;

    while (secret[n] != '\0' && word[n] == secret[n]) {
        n++;
    }
    return n;
}

static char any_letter(void)
{
    return (char)('a' + rand() % 26);
}

/* Hands back the number of attempts. */
static long climb(char best[LENGTH + 1])
{
    long attempts = 0;

    while (steps(best) < LENGTH) {
        char word[LENGTH + 1] = "";

        strcpy(word, best);
        word[rand() % LENGTH] = any_letter();
        if (steps(word) >= steps(best)) {
            strcpy(best, word);
        }
        attempts++;
    }
    return attempts;
}

static bool guess_blindly(void)
{
    for (long i = 0; i < LIMIT; i++) {
        char word[LENGTH + 1] = "";

        for (int k = 0; k < LENGTH; k++) {
            word[k] = any_letter();
        }
        if (steps(word) == LENGTH) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    char word[LENGTH + 1] = "aaaaaa";

    srand(1);

    long attempts = climb(word);

    printf("climbing: %s, %s\n", word,
           attempts < 10000 ? "fewer than 10000 attempts" : "many attempts");
    printf("blind: %s\n", guess_blindly() ? "opened" : "gave up");
    return 0;
}
