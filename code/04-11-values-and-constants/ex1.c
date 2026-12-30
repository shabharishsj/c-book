#include <stdio.h>

enum { WIDTH = 10, BORDER = 2, INNER = WIDTH - BORDER };

int main(void)
{
    enum { DOUBLE_WIDTH = WIDTH * 2 };

    printf("%d\n", INNER);
    printf("%d\n", 3 * INNER);
    printf("%d\n", DOUBLE_WIDTH / 4);
    return 0;
}
