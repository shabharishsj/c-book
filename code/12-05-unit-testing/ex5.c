#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LONGEST_RUN = 9, TEXTS = 1000, SIZE = 200 };

static bool is_letter(char c)
{
    return c >= 'a' && c <= 'z';
}

static bool pack(const char *text, char *out, size_t size)
{
    size_t used = 0;

    while (*text != '\0') {
        int run = 1;

        if (!is_letter(*text)) {
            return false;
        }
        while (run < LONGEST_RUN && text[run] == *text) {
            run++;
        }
        if (used + 3 > size) {          /* letter, digit, end mark */
            return false;
        }
        out[used++] = *text;
        if (run > 1) {
            out[used++] = (char)('0' + run);
        }
        text += run;
    }
    if (used >= size) {
        return false;
    }
    out[used] = '\0';
    return true;
}

static bool unpack(const char *packed, char *out, size_t size)
{
    size_t used = 0;

    while (*packed != '\0') {
        char letter = *packed;
        size_t run = 1;

        if (!is_letter(letter)) {
            return false;
        }
        packed++;
        if (*packed >= '2' && *packed <= '9') {
            run = (size_t)(*packed - '0');
            packed++;
        }
        if (run >= size - used) {
            return false;
        }
        memset(out + used, letter, run);
        used += run;
    }
    if (used >= size) {
        return false;
    }
    out[used] = '\0';
    return true;
}

static bool comes_back(const char *text)
{
    char packed[SIZE] = "";
    char back[SIZE] = "";

    return pack(text, packed, sizeof packed)
        && unpack(packed, back, sizeof back)
        && strcmp(text, back) == 0
        && strlen(packed) <= strlen(text);
}

static int test_with_chance(void)
{
    int failures = 0;

    srand(1);
    for (int i = 0; i < TEXTS; i++) {
        char text[31] = "";
        int length = rand() % 31;

        for (int k = 0; k < length; k++) {
            text[k] = "abc"[rand() % 3];
        }
        if (!comes_back(text)) {
            printf("failed: \"%s\"\n", text);
            failures++;
        }
    }
    return failures;
}

int main(int argc, char *argv[])
{
    char packed[SIZE] = "";
    char back[SIZE] = "";

    if (argc != 2 || !pack(argv[1], packed, sizeof packed)
        || !unpack(packed, back, sizeof back)) {
        fprintf(stderr, "Usage: ex5 TEXT\n");
        return 2;
    }
    printf("%s\n%s\n", packed, back);

    int failures = test_with_chance();

    printf("%d texts, %d failed\n", TEXTS, failures);
    return failures == 0 ? 0 : 1;
}
