#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(4 * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    list[0] = 42;

    int *first = &list[0];
    int *larger = realloc(list, 100000 * sizeof *larger);

    if (larger == NULL) {
        free(list);
        return 1;
    }
    printf("%s\n", *first == 42 ? "still 42" : "something else");
    free(larger);
    return 0;
}
