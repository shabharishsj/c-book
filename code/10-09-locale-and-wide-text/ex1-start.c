#include <locale.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>

int main(void)
{
    const wchar_t *text = L"Übung 1: Öl";
    int count = 0;

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    for (size_t i = 0; text[i] != L'\0'; i++) {
        count += iswupper((wint_t)text[i]) != 0;
    }
    printf("%zu %d\n", wcslen(text), count);
    return 0;
}
