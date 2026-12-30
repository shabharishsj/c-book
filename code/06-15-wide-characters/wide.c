#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(void)
{
    const char *narrow = "Zoë";
    const wchar_t *wide = L"Zoë";

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    printf("narrow: %zu elements of %zu byte\n", strlen(narrow), sizeof narrow[0]);
    printf("wide:   %zu elements of %zu bytes\n", wcslen(wide), sizeof wide[0]);
    printf("%ls, third character: %lc\n", wide, (wint_t)wide[2]);
    return 0;
}
