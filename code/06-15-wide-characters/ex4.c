#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

enum { MAX = 200 };

int main(void)
{
    char line[MAX] = "";
    wchar_t wide[MAX] = L"";

    setlocale(LC_ALL, "");
    if (fgets(line, sizeof line, stdin) == NULL) {
        printf("Not valid.\n");
        return 1;
    }
    line[strcspn(line, "\r\n")] = '\0';

    size_t n = mbstowcs(wide, line, MAX);

    if (n == (size_t)-1) {
        printf("Not valid.\n");
        return 1;
    }
    for (size_t i = 0; i < n; i++) {
        wint_t c = (wint_t)wide[i];

        if (i == 0 || iswspace((wint_t)wide[i - 1])) {
            wide[i] = (wchar_t)towupper(c);
        } else {
            wide[i] = (wchar_t)towlower(c);
        }
    }
    printf("%ls\n", wide);
    return 0;
}
