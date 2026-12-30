#include <locale.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("%zu\n", MB_CUR_MAX);        /* the most bytes for one character */
    if (setlocale(LC_ALL, "C.UTF-8") != NULL) {
        printf("%zu\n", MB_CUR_MAX);
    }
    return 0;
}
