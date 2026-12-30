#include <locale.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>

int main(void)
{
    const wchar_t *text = L"Grüße, Ωmega 7!";
    int letters = 0;
    int capitals = 0;
    int others = 0;

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    for (size_t i = 0; text[i] != L'\0'; i++) {
        wint_t c = (wint_t)text[i];

        letters += iswalpha(c) != 0;
        capitals += iswupper(c) != 0;
        others += iswalpha(c) == 0;
    }
    printf("%ls\n", text);
    printf("%d letters, %d of them capitals, %d others\n",
           letters, capitals, others);
    return 0;
}
