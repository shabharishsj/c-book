#include <stdio.h>

void reverse(int *first, int *end)
{
    int *left = first;
    int *right = end;

    while (left != right) {
        int kept = *left;

        *left = *right;
        *right = kept;
        left++;
        right--;
    }
}

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};

    reverse(a, a + 4);
    for (int i = 0; i < 5; i++) {
        printf("%d ", *a + i);
    }
    printf("\n");
    return 0;
}
