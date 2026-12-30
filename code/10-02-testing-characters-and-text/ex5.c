#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define DIGITS "0123456789"
#define LETTERS "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_"
#define SIGNS "+-*/()"

enum kind { KIND_NAME, KIND_NUMBER, KIND_SIGN };

static const char *const kind_names[] = {
    [KIND_NAME] = "name", [KIND_NUMBER] = "number", [KIND_SIGN] = "sign"
};

/* The length of the token at the start of text, or 0. */
static size_t next_token(const char *text, enum kind *kind)
{
    if (*text == '\0') {
        return 0;
    }
    if (isdigit((unsigned char)*text)) {
        *kind = KIND_NUMBER;
        return strspn(text, DIGITS ".");
    }
    if (strchr(SIGNS, *text) != NULL) {
        *kind = KIND_SIGN;
        return 1;
    }
    *kind = KIND_NAME;
    return strspn(text, LETTERS DIGITS);
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: tokens FORMULA\n");
        return 2;
    }

    const char *p = argv[1] + strspn(argv[1], " \t\n");

    while (*p != '\0') {
        enum kind kind = KIND_NAME;
        size_t length = next_token(p, &kind);

        if (length == 0) {
            fprintf(stderr, "unknown character at index %td\n", p - argv[1]);
            return 1;
        }
        printf("%-7s %.*s\n", kind_names[kind], (int)length, p);
        p += length;
        p += strspn(p, " \t\n");
    }
    return 0;
}
