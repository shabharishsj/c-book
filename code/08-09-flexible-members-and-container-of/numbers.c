#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct numbers {
    size_t count;
    int items[];
};

/* The caller frees the result with free. NULL if there is no memory. */
static struct numbers *numbers_new(size_t count)
{
    struct numbers *n = NULL;

    if (count > (SIZE_MAX - sizeof *n) / sizeof n->items[0]) {
        return NULL;
    }
    n = calloc(1, sizeof *n + count * sizeof n->items[0]);
    if (n != NULL) {
        n->count = count;
    }
    return n;
}

int main(void)
{
    struct numbers *squares = numbers_new(5);

    if (squares == NULL) {
        return 1;
    }
    for (size_t i = 0; i < squares->count; i++) {
        squares->items[i] = (int)(i * i);
    }
    for (size_t i = 0; i < squares->count; i++) {
        printf("%d ", squares->items[i]);
    }
    printf("\n");
    free(squares);
    return 0;
}
