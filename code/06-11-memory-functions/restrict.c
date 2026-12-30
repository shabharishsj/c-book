#include <stdio.h>

void add_to_all(int count, int *restrict list, const int *restrict amount)
{
    for (int i = 0; i < count; i++) {
        list[i] += *amount;
    }
}

int main(void)
{
    int a[3] = {1, 2, 3};
    int ten = 10;

    add_to_all(3, a, &ten);
    printf("%d %d %d\n", a[0], a[1], a[2]);
    return 0;
}
