#include <locale.h>
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    const wchar_t *line = L"größe=42;farbe=grün";
    wchar_t copy[40] = L"";
    wchar_t *place = NULL;

    if (setlocale(LC_ALL, "") == NULL || wcslen(line) >= 40) {
        return 1;
    }
    wcscpy(copy, line);
    for (wchar_t *part = wcstok(copy, L";", &place); part != NULL;
         part = wcstok(NULL, L";", &place)) {
        wchar_t *equals = wcschr(part, L'=');

        if (equals != NULL) {
            *equals = L'\0';
            printf("%ls (%zu letters): %ls\n", part, wcslen(part), equals + 1);
        }
    }
    printf("as a number: %ld\n", wcstol(L"42;", NULL, 10));
    return 0;
}
