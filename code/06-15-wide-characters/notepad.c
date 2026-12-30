#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

int main(void)
{
    const char *text = "this app can break";
    wchar_t wide[20] = L"";
    size_t n = strlen(text) / 2;

    for (size_t i = 0; i < n; i++) {
        unsigned int low = (unsigned char)text[2 * i];
        unsigned int high = (unsigned char)text[2 * i + 1];

        wide[i] = (wchar_t)(high << 8 | low);
    }
    wide[n] = L'\0';

    setlocale(LC_ALL, "");
    printf("%s\n%ls\n", text, wide);
    return 0;
}
