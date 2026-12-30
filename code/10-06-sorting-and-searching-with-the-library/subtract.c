#include <stdio.h>
#include <stdlib.h>

static int compare(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;       /* BROKEN - do not copy */
}

int main(void)
{
    int numbers[] = {2000000000, 5, -2000000000};

    qsort(numbers, 3, sizeof numbers[0], compare);
    printf("%d %d %d\n", numbers[0], numbers[1], numbers[2]);
    return 0;
}
