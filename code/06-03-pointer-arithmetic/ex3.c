#include <stdio.h>

void reverse(int *first, int *end)
{
    while (first < end) {
        int kept = *first;

        end--;
        *first = *end;
        *end = kept;
        first++;
    }
}

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};

    reverse(a, a + 5);
    for (int i = 0; i < 5; i++) {
        printf("%d ", a[i]);
    }
    printf("\n");
    return 0;
}
