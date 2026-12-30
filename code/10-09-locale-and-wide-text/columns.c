#include <locale.h>
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    const char *const narrow[] = {"Anna", "Jürgen", "Zoë"};
    const wchar_t *const wide[] = {L"Anna", L"Jürgen", L"Zoë"};

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        int gap = 10 - (int)wcslen(wide[i]);

        printf("%-10s|      %ls%*s|\n", narrow[i], wide[i], gap, "");
    }
    return 0;
}
