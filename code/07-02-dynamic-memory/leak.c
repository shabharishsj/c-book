#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(5 * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    list[0] = 1;
    printf("%d\n", list[0]);
    return 0;
}
