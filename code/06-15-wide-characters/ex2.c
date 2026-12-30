#include <assert.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

int count_letters(const char *text)
{
    wchar_t wide[128] = L"";
    size_t n = mbstowcs(wide, text, 128);
    int letters = 0;

    if (n == (size_t)-1 || n == 128) {
        return -1;
    }
    for (size_t i = 0; i < n; i++) {
        if (iswalpha((wint_t)wide[i])) {
            letters++;
        }
    }
    return letters;
}

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    assert(count_letters("") == 0);
    assert(count_letters("Zoë, 42!") == 3);
    assert(count_letters("жук + ß") == 4);
    assert(count_letters("\xff") == -1);
    printf("All tests passed.\n");
    return 0;
}
