#include <assert.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>

int count_letters(const char *text)
{
    return 0;
}

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    assert(count_letters("") == 0);
    assert(count_letters("Zoë, 42!") == 3);
    assert(count_letters("жук + ß") == 4);
    assert(count_letters("\xff") == -1);
    printf("All tests passed.\n");
    return 0;
}
