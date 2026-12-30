#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *formula = "width*height+2";
    const char *found = strpbrk(formula, "+-*/");

    if (found != NULL) {
        printf("first operator '%c' at index %td\n", *found, found - formula);
    }
    return 0;
}
