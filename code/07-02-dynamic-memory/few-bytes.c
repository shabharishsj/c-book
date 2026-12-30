#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *list = malloc(10);

    if (list == NULL) {
        return 1;
    }
    for (int i = 0; i < 10; i++) {
        list[i] = i;
    }
    printf("filled\n");
    free(list);
    return 0;
}
