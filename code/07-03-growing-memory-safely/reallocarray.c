#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    volatile size_t from_outside = SIZE_MAX / 4 + 2;
    int *list = reallocarray(NULL, from_outside, sizeof *list);

    if (list == NULL) {
        printf("refused\n");
        return 0;
    }
    printf("accepted?! %p\n", (void *)list);
    free(list);
    return 0;
}
