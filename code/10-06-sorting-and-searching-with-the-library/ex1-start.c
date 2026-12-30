#include <stdio.h>
#include <stdlib.h>

static int compare(const void *a, const void *b)
{
    int x = abs(*(const int *)a);
    int y = abs(*(const int *)b);

    return (x > y) - (x < y);
}

int main(void)
{
    int list[] = {-9, 4, 1, -6};

    qsort(list, 4, sizeof list[0], compare);
    for (int i = 0; i < 4; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
