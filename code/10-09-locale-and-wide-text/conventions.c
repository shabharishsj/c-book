#include <locale.h>
#include <stdio.h>

int main(void)
{
    if (setlocale(LC_ALL, "") == NULL) {
        return 1;
    }

    const struct lconv *l = localeconv();

    printf("point [%s], thousands [%s], money [%s] [%s]\n", l->decimal_point,
           l->thousands_sep, l->currency_symbol, l->int_curr_symbol);
    return 0;
}
