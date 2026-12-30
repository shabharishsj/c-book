#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(3 * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    for (int i = 0; i < 3; i++) {
        *list = i;
        list++;
    }
    printf("filled\n");
    free(list - 2);
    return 0;
}
