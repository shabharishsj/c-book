#include <locale.h>
#include <stdio.h>

int main(void)
{
    locale_t german = newlocale(LC_ALL_MASK, "de_DE.UTF-8", (locale_t)0);

    if (german == (locale_t)0) {
        printf("German is not installed.\n");
        return 0;
    }
    printf("%.1f\n", 21.5);

    locale_t old = uselocale(german);

    printf("%.1f\n", 21.5);
    uselocale(old);
    printf("%.1f\n", 21.5);
    freelocale(german);
    return 0;
}
