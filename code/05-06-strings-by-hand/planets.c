#include <stdio.h>

enum { COUNT = 4, WIDTH = 8 };

int main(void)
{
    char planets[COUNT][WIDTH] = {"Mercury", "Venus", "Earth", "Mars"};

    for (int i = 0; i < COUNT; i++) {
        printf("%d. %s, first letter %c\n", i + 1, planets[i], planets[i][0]);
    }
    return 0;
}
