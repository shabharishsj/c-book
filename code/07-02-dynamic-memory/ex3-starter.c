#include <stdio.h>
#include <stdlib.h>

int *make_squares(int n)
{
    int *list = malloc((size_t)n);

    for (int i = 0; i <= n; i++) {
        list[i] = i * i;
    }
    free(list);
    return list;
}

int main(void)
{
    int n = 5;
    int *squares = make_squares(n);

    for (int i = 0; i < n; i++) {
        printf("%d ", squares[i]);
    }
    printf("\n");
    return 0;
}
