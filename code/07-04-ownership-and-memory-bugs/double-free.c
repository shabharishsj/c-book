#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *a = malloc(4 * sizeof *a);
    int *b = a;

    printf("start\n");
    free(a);
    free(b);
    return 0;
}
