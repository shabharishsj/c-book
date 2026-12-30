#include <locale.h>
#include <stdio.h>
#include <wctype.h>

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    printf("i -> %lc, I -> %lc\n", towupper(L'i'), towlower(L'I'));
    return 0;
}
