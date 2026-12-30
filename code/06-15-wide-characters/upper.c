#include <locale.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>

int main(void)
{
    wchar_t word[] = L"crêpe жук";

    setlocale(LC_ALL, "");
    for (size_t i = 0; word[i] != L'\0'; i++) {
        word[i] = (wchar_t)towupper((wint_t)word[i]);
    }
    printf("%ls\n", word);
    return 0;
}
