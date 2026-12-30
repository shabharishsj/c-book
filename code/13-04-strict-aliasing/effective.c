#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    void *place = malloc(8);

    if (place == NULL) {
        return EXIT_FAILURE;
    }

    int *as_int = place;
    float *as_float = place;

    *as_int = 5;                        /* now it is an int */
    printf("%d\n", *as_int);
    *as_float = 1.5f;                   /* now it is a float */
    printf("%.1f\n", (double)*as_float);
    /* printf("%d\n", *as_int);            not allowed any more */
    free(place);
    return EXIT_SUCCESS;
}
