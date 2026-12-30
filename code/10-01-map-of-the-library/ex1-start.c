#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    div_t a = div(200, 60);
    div_t b = div(a.rem, 7);

    printf("%d %d\n", a.quot, a.rem);
    printf("%d %d\n", b.quot, b.rem);
    printf("%d\n", abs(b.rem - a.rem));
    return 0;
}
