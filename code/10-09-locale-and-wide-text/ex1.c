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
        wint_t c = (wint_t)text[i];

        count += iswalpha(c) != 0;
        printf("%lc", towlower(c));
    }
    printf(" %d\n", count);
    return 0;
}
