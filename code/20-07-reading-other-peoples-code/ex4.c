#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

/* Some servers send .5, but JSON demands 0.5. Puts the 0 in front, except in texts.
   Returns false if out is too small. There must be no \" in the texts. */
static bool repair_numbers(const char *in, char *out, size_t size)
{
    bool in_text = false;
    char before = ' ';
    size_t used = 0;

    for (; *in != '\0'; in++) {
        bool is_missing = *in == '.' && !in_text && !isdigit((unsigned char)before);

        if (used + (is_missing ? 2 : 1) >= size) {
            return false;
        }
        if (is_missing) {
            out[used] = '0';
            used++;
        }
        out[used] = *in;
        used++;
        if (*in == '"') {
            in_text = !in_text;
        }
        before = *in;
    }
    out[used] = '\0';
    return true;
}

int main(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        char repaired[40];

        printf("%s\n", repair_numbers(argv[i], repaired, sizeof repaired) ? repaired
                                                                         : "too long");
    }
    return 0;
}
