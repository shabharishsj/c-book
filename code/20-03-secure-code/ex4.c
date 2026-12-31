#include <stdio.h>
#include <string.h>

#define MAX_LENGTH 20

/* Prints one piece. Returns NULL if it is all right, and *used is its size.
   Otherwise, returns the reason. */
static const char *print_piece(const char *piece, size_t *used)
{
    size_t digits = strspn(piece, "0123456789");
    size_t length = 0;

    if (digits < 1 || digits > 2 || piece[digits] != ':') {
        return "bad length";
    }
    if (digits == 2 && piece[0] == '0') {
        return "bad length";
    }
    for (size_t i = 0; i < digits; i++) {
        length = length * 10 + (size_t)(piece[i] - '0');
    }
    if (length > MAX_LENGTH) {
        return "bad length";
    }

    const char *text = piece + digits + 1;

    if (strlen(text) < length) {
        return "shorter than it says";
    }
    if (text[length] != ',') {
        return "no comma";
    }
    printf("[%.*s]\n", (int)length, text);
    *used = digits + 1 + length + 1;
    return NULL;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "usage: ex4 TEXT\n");
        return 1;
    }

    size_t at = 0;

    while (argv[1][at] != '\0') {
        size_t used = 0;
        const char *reason = print_piece(argv[1] + at, &used);

        if (reason != NULL) {
            fprintf(stderr, "error at %zu: %s\n", at, reason);
            return 1;
        }
        at += used;
    }
    return 0;
}
