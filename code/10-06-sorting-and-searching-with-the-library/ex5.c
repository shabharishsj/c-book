#include <stdio.h>
#include <string.h>

static const char *const words[] = {
    "bar", "bark", "barn", "base", "bat", "bath",
    "bean", "bee", "beer", "car", "card"
};

enum { WORDS = sizeof words / sizeof words[0] };

/* The index of the first word that is not smaller than text, or count. */
static size_t first_not_less(const char *const *list, size_t count,
                             const char *text)
{
    size_t low = 0;
    size_t high = count;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (strcmp(list[middle], text) < 0) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: ex5 BEGINNING\n");
        return 2;
    }

    size_t length = strlen(argv[1]);
    size_t first = first_not_less(words, WORDS, argv[1]);
    size_t i = first;

    while (i < WORDS && strncmp(words[i], argv[1], length) == 0) {
        printf("%s\n", words[i]);
        i++;
    }
    if (i == first) {
        printf("no suggestion\n");
        return 1;
    }
    return 0;
}
