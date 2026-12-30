#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t huge = SIZE_MAX / 4;
    int *p = malloc(huge);

    if (p == NULL) {
        printf("No memory for %zu bytes\n", huge);
        return 1;
    }
    printf("A remarkable computer: %p\n", (void *)p);
    free(p);
    return 0;
}
