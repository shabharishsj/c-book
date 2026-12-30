#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"

enum { ROUNDS = 5000, SIZE = 300 };

static const char start[] = "version = 1\ntarget = 21.5\nmode = frost\n";

/* Repeats one character of the text up to 40 times, at a random place. */
static void stretch(char *text)
{
    size_t length = strlen(text);
    size_t place = (size_t)rand() % length;
    size_t times = (size_t)rand() % 40;

    if (length + times < SIZE) {
        memmove(text + place + times, text + place, length - place + 1);
        memset(text + place, text[place + times], times);
    }
}

int main(void)
{
    srand(1);                                   /* the same rounds each time */
    for (int i = 0; i < ROUNDS; i++) {
        char text[SIZE] = "";
        struct settings s = {.target = START_TARGET, .mode = MODE_AUTO};
        FILE *file = tmpfile();

        if (file == NULL) {
            perror("tmpfile");
            return EXIT_FAILURE;
        }
        strcpy(text, start);
        for (int n = rand() % 4; n > 0; n--) {
            stretch(text);
        }
        fputs(text, file);
        rewind(file);
        storage_read(file, &s);
        fclose(file);
        if (s.target < TARGET_MIN || s.target > TARGET_MAX || s.mode >= MODE_COUNT) {
            printf("round %d: impossible settings from\n%s", i, text);
            return EXIT_FAILURE;
        }
    }
    printf("%d rounds, nothing found\n", ROUNDS);
    return EXIT_SUCCESS;
}
