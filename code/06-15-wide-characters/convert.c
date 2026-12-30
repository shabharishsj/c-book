#include <locale.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

/* Writes text with a capital first letter into to. */
bool capitalise(char *to, size_t size, const char *text)
{
    wchar_t wide[64] = L"";
    size_t n = mbstowcs(wide, text, 64);

    if (n == (size_t)-1 || n == 64) {
        return false;    /* not valid, or too long */
    }
    wide[0] = (wchar_t)towupper((wint_t)wide[0]);

    size_t written = wcstombs(to, wide, size);

    return written != (size_t)-1 && written < size;
}

int main(void)
{
    const char *words[] = {"élan", "über", "plain", "bad\xff"};
    char result[32] = "";

    setlocale(LC_ALL, "");
    for (size_t i = 0; i < 4; i++) {
        if (capitalise(result, sizeof result, words[i])) {
            printf("%s\n", result);
        } else {
            printf("word %zu cannot be converted\n", i);
        }
    }
    return 0;
}
