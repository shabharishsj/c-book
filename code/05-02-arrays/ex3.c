#include <stdio.h>

enum { SIZE = 5 };

int main(void)
{
    int from[SIZE] = {1, 2, 3, 4, 5};
    int to[SIZE] = {0};

    for (int i = 0; i < SIZE; i++) {
        to[i] = from[SIZE - 1 - i];
    }
    for (int i = 0; i < SIZE; i++) {
        printf("%d ", to[i]);
    }
    printf("\n");
    return 0;
}
