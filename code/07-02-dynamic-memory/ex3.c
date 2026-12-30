#include <stdio.h>
#include <stdlib.h>

/* The caller must give the result back with free. NULL if there is no memory. */
int *make_squares(int n)
{
    int *list = malloc((size_t)n * sizeof *list);

    if (list == NULL) {
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        list[i] = i * i;
    }
    return list;
}

int main(void)
{
    int n = 5;
    int *squares = make_squares(n);

    if (squares == NULL) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        printf("%d ", squares[i]);
    }
    printf("\n");
    free(squares);
    return 0;
}
