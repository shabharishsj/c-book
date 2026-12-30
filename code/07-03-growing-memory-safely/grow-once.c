#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(2 * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    list[0] = 10;
    list[1] = 20;

    int *larger = realloc(list, 4 * sizeof *larger);

    if (larger == NULL) {
        printf("No room for more, but %d and %d are safe.\n", list[0], list[1]);
        free(list);
        return 1;
    }
    list = larger;
    list[2] = 30;
    list[3] = 40;

    for (int i = 0; i < 4; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    free(list);
    return 0;
}
