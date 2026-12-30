#include <stdio.h>

void copy(int *to, const int *from, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        to[i] = from[i];
    }
}

int main(void)
{
    int list[6] = {1, 2, 3, 4, 5, 0};

    copy(list + 1, list, 5);
    list[0] = 99;
    for (int i = 0; i < 6; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
