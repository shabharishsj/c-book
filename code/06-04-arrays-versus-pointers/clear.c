#include <stdio.h>

void clear(int *list)
{
    for (size_t i = 0; i < sizeof list / sizeof *list; i++) {
        list[i] = 0;
    }
}

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};

    clear(a);
    printf("%d %d %d %d %d\n", a[0], a[1], a[2], a[3], a[4]);
    return 0;
}
