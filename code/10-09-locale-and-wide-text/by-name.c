#include <locale.h>
#include <stdio.h>
#include <wctype.h>

int main(void)
{
    const char *const names[] = {"alpha", "upper", "digit"};

    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        printf("%s: %s\n", names[i],
               iswctype(L'Ä', wctype(names[i])) ? "yes" : "no");
    }
    printf("%lc\n", towctrans(L'Ä', wctrans("tolower")));
    return 0;
}
