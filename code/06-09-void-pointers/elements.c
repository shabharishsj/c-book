#include <stdio.h>

void clear(void *data, size_t size)
{
    unsigned char *p = data;

    for (size_t i = 0; i < size; i++) {
        p[i] = 0;
    }
}

int main(void)
{
    int list[4] = {1, 2, 3, 4};

    clear(list, 4);
    printf("%d %d %d %d\n", list[0], list[1], list[2], list[3]);
    return 0;
}
