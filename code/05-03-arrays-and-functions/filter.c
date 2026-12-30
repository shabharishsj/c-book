#include <stdio.h>

/* Copies the values from low to high. Hands back how many there were.
   to must have room for count elements. */
size_t keep_range(int to[], const int from[], size_t count, int low, int high)
{
    size_t used = 0;

    for (size_t i = 0; i < count; i++) {
        if (from[i] >= low && from[i] <= high) {
            to[used] = from[i];
            used++;
        }
    }
    return used;
}

int main(void)
{
    int measured[] = {21, 999, 22, 20, -300, 23};
    int good[6] = {0};
    size_t n = keep_range(good, measured, 6, -50, 60);

    printf("%zu good values:", n);
    for (size_t i = 0; i < n; i++) {
        printf(" %d", good[i]);
    }
    printf("\n");
    return 0;
}
