#include <stdio.h>

int total(const int list[], size_t count)
{
    int sum = 0;

    for (size_t i = 0; i < count; i++) {
        sum += list[i];
    }
    return sum;
}

int main(void)
{
    int a[6] = {1, 2, 3, 4, 5, 6};
    int single = 9;

    printf("%d\n", total(a, 6));
    printf("%d\n", total(a + 2, 3));
    printf("%d\n", total(&single, 1));
    return 0;
}
