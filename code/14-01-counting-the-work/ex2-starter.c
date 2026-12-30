#include <stdio.h>

static int count_common(const int *a, int n, const int *b, int m, int *steps)
{
    int common = 0;
    int i = 0;
    int k = 0;

    while (i < n && k < m) {
        (*steps)++;
        /* your code here: compare a[i] and b[k], and move on */
        (void)a;
        (void)b;
        break;
    }
    return common;
}

int main(void)
{
    int a[] = {2, 3, 5, 8, 13, 21};
    int b[] = {1, 2, 3, 4, 5, 6, 7, 8};
    int steps = 0;
    int common = count_common(a, 6, b, 8, &steps);

    printf("%d common, %d steps\n", common, steps);
    return 0;
}
