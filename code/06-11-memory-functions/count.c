#include <stdio.h>
#include <string.h>

int main(void)
{
    int from[5] = {1, 2, 3, 4, 5};
    int to[5] = {0};

    memcpy(to, from, 5);
    printf("%d %d %d\n", to[0], to[1], to[2]);
    return 0;
}
