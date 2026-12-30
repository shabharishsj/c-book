#include <stdio.h>
#include <string.h>

int main(void)
{
    int list[6] = {1, 2, 3, 4, 5, 0};

    memmove(list + 1, list, 5 * sizeof list[0]);
    list[0] = 99;
    for (int i = 0; i < 6; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
