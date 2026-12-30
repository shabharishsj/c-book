#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *a = calloc(4, sizeof *a);
    int *b = a;

    if (a == NULL) {
        return 1;
    }
    a[1] = 5;
    b[2] = a[1] + 1;
    b++;
    *b += 10;
    printf("%d %d %d %d\n", a[0], a[1], a[2], a[3]);
    printf("%d\n", b[1]);
    free(b - 1);
    return 0;
}
